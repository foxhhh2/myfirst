#include <memory>
#include <sys/epoll.h>
#include <cassert>
#include <cstring>
#include <cstdint>
#include <algorithm>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include "server/iomanager.h"
#include "server/logdefine.h"

namespace fox{

static std::shared_ptr<Logger> g_logger=LOGGER("system");

IOManager* IOManager::GetThis(){
    return dynamic_cast<IOManager*>(scheduler::GetThis());
}

IOManager::IOManager(size_t threads,bool use_caller,const std::string_view name):scheduler(threads,use_caller,name){
    m_epfd=epoll_create(13);
    assert(m_epfd>0);
    assert(pipe(m_ticklefds)==0);

    epoll_event ev;
    memset(&ev,0,sizeof(epoll_event));
    // tickle 管道用水平触发（不要 EPOLLET）：写一个字节必须唤醒【所有】阻塞在 epoll_wait 的线程，
    // 而不是只唤醒一个。否则多个调度线程共用一个 epfd 时，单次 tickle 可能被其中一个线程
    // “吃掉”，其余 idle 线程永远等不到唤醒（关停时会死锁在 join 上）。
    ev.events=EPOLLIN;
    ev.data.fd=m_ticklefds[0];
    SetNonblock(m_ticklefds[0]);
    assert(epoll_ctl(m_epfd,EPOLL_CTL_ADD,m_ticklefds[0],&ev)==0);

    contextResize(32);
    start();
}

IOManager::~IOManager(){
    stop();   // 先停调度器（join 工作线程，结束 epoll_wait），再关闭 fd，避免工作线程还在用已关闭的 fd
    close(m_ticklefds[0]);
    close(m_ticklefds[1]);
    close(m_epfd);

    for(auto& i:m_fdcontexts){
        delete i;
    }
}

int IOManager::addEvent(int fd,event ev,std::function<void()> cb){
    if(cb){
        Task<> ta=Task<>::ToTask(cb);
        return addEvent(fd,ev,std::move(ta));
    }
    return addEvent(fd,ev,coroutine::GetThis());
}

int IOManager::addEvent(int fd,event ev,std::shared_ptr<coroutine> co){
    if(fd<0){
        LOG_ERROR(g_logger)<<"IOManager::addEvent: fd="<<fd<<"<0";
        return false;
    }

    FdContext* fd_ctx;
    {
        std::lock_guard<std::shared_mutex> lock_gad(m_sh_mtx);
        if(m_fdcontexts.size()<=fd){
            contextResize(static_cast<size_t>(fd*1.5));
        }
        fd_ctx=m_fdcontexts[fd];
    }
    std::lock_guard<std::mutex> uq_lock(fd_ctx->mtx);
    if(fd_ctx->ev&ev){
        LOG_ERROR(g_logger)<<"addEvent assert fd="<<fd<<" event="<<ev<<" context.event="<<m_fdcontexts[fd]->ev;
        return 1;
    }
    
    int op=fd_ctx->ev ? EPOLL_CTL_MOD:EPOLL_CTL_ADD;
    epoll_event evt;
    memset(&evt,0,sizeof(epoll_event));
    evt.events=EPOLLET|fd_ctx->ev|ev;
    evt.data.ptr=fd_ctx;

    if(std::lock_guard<std::shared_mutex> lock(m_sh_mtx);epoll_ctl(m_epfd,op,fd,&evt)){
        LOG_FMT_ERROR(g_logger,"epoll_ctl(%d, %d, %d, %d); return (%d) (%s)",m_epfd,op,fd,evt.events,errno,strerror(errno));
        return -1;
    }

    fd_ctx->ev=static_cast<event>(ev|fd_ctx->ev);
    FdContext::EventContext* ev_ctx=fd_ctx->getEventContext(ev);
    if(ev_ctx==nullptr){
        LOG_ERROR(g_logger)<<"IOManager::addEvent: too many event";
        return -1;
    }
    ev_ctx->sch=this;   // 事件归属的调度器就是本 IOManager（调用方线程未必已 SetThis）
    ev_ctx->co=co;
    m_pendingEventCount++;
    
    tickle();   // 唤醒可能正阻塞在 epoll_wait 的 idle 线程，让它注意到新注册的 fd
    return 0;
}

int IOManager::addEvent(int fd,event ev,Task<>&& t){
    Task ta(std::move(t));
    return addEvent(fd,ev,std::make_shared<coroutine>(std::exchange(ta.m_handle,nullptr)));
}

bool IOManager::delEvent(int fd,event ev){
    if(fd<0){
        LOG_ERROR(g_logger)<<"IOManager::delEvent: fd="<<fd<<"<0";
        return false;
    }

    FdContext* fd_ctx;
    {
        std::shared_lock<std::shared_mutex> sh_lock(m_sh_mtx);
        if(m_fdcontexts.size()<=fd){
            return false;
        }
        fd_ctx=m_fdcontexts[fd];
    }

    std::lock_guard<std::mutex> uq_lock(fd_ctx->mtx);
    if(!(fd_ctx->ev&ev)){
        return false;
    }
    event new_ev=static_cast<event>(fd_ctx->ev&(~ev));
    int op=new_ev ? EPOLL_CTL_MOD:EPOLL_CTL_DEL;
    epoll_event evt;
    memset(&evt,0,sizeof(epoll_event));
    evt.events=new_ev|EPOLLET;
    evt.data.ptr=fd_ctx;
    if(std::lock_guard<std::shared_mutex> lock(m_sh_mtx);epoll_ctl(m_epfd,op,fd,&evt)){
        LOG_FMT_ERROR(g_logger,"epoll_ctl(%d, %d, %d, %d); return (%d) (%s)",m_epfd,op,fd,evt.events,errno,strerror(errno));
        return false;
    }

    fd_ctx->ev=new_ev;
    if(fd_ctx->ev&READ&ev){
        FdContext::EventContext* ev_ctx=fd_ctx->getEventContext(READ);
        fd_ctx->resetEventContext(*ev_ctx);
        m_pendingEventCount--;
    }
    if(fd_ctx->ev&WRITE&ev){
        FdContext::EventContext* ev_ctx=fd_ctx->getEventContext(WRITE);
        fd_ctx->resetEventContext(*ev_ctx);
        m_pendingEventCount--;
    };
    return true;
}

bool IOManager::cancelEvent(int fd,event ev){
    if(fd<0){
        LOG_ERROR(g_logger)<<"IOManager::cancelEvent: fd="<<fd<<"<0";
        return false;
    }

    FdContext* fd_ctx;
    {
        std::shared_lock<std::shared_mutex> sh_lock(m_sh_mtx);
        if(m_fdcontexts.size()<=fd){
            return false;
        }
        fd_ctx=m_fdcontexts[fd];
    }

    std::lock_guard<std::mutex> uq_lock(fd_ctx->mtx);
    if(!(fd_ctx->ev&ev)){
        return false;
    }
    event new_ev=static_cast<event>(fd_ctx->ev&(~ev));
    int op=new_ev ? EPOLL_CTL_MOD:EPOLL_CTL_DEL;
    epoll_event evt;
    memset(&evt,0,sizeof(epoll_event));
    evt.events=new_ev|EPOLLET;
    evt.data.ptr=fd_ctx;
    if(std::lock_guard<std::shared_mutex> lock(m_sh_mtx);epoll_ctl(m_epfd,op,fd,&evt)){
        LOG_FMT_ERROR(g_logger,"epoll_ctl(%d, %d, %d, %d); return (%d) (%s)",m_epfd,op,fd,evt.events,errno,strerror(errno));
        return false;
    }

    if(fd_ctx->ev&READ&ev){
        fd_ctx->triggerEvent(READ);
        m_pendingEventCount--;
    }
    if(fd_ctx->ev&WRITE&ev){
        fd_ctx->triggerEvent(WRITE);
        m_pendingEventCount--;
    }
    return true;
}

bool IOManager::cancelAll(int fd){
    if(fd<0){
        LOG_ERROR(g_logger)<<"IOManager::cancelAll: fd="<<fd<<"<0";
        return false;
    }

    FdContext* fd_ctx;
    {
        std::shared_lock<std::shared_mutex> sh_lock(m_sh_mtx);
        if(m_fdcontexts.size()<=fd){
            return false;
        }
        fd_ctx=m_fdcontexts[fd];
    }

    std::lock_guard<std::mutex> uq_lock(fd_ctx->mtx);
    if(!fd_ctx->ev){
        return false;
    }

    if(std::lock_guard<std::shared_mutex> lock(m_sh_mtx);epoll_ctl(m_epfd,EPOLL_CTL_DEL,fd,nullptr)){
        LOG_FMT_ERROR(g_logger,"epoll_ctl(%d, EPOLL_CTL_DEL, %d, %d); return (%d) (%s)",m_epfd,fd,fd_ctx->ev,errno,strerror(errno));
        return false;
    }

    if(fd_ctx->ev&READ){
        fd_ctx->triggerEvent(READ);
        m_pendingEventCount--;
    }
    if(fd_ctx->ev&WRITE){
        fd_ctx->triggerEvent(WRITE);
        m_pendingEventCount--;
    }
    assert(fd_ctx->ev==0);
    return true;
}

void IOManager::contextResize(size_t size){
    size_t presize=m_fdcontexts.size();
    if(presize<size){
        m_fdcontexts.resize(size);
        for(size_t i=presize;i<size;i++){
            if(m_fdcontexts[i]==nullptr){
                m_fdcontexts[i]=new FdContext;
                m_fdcontexts[i]->fd=i;
            }
        }
    }
}

void IOManager::tickle(){
    write(m_ticklefds[1],"T",1);
}

bool IOManager::stopping(){
    std::shared_lock<std::shared_mutex> sh_lock(m_sh_mtx);
    return m_pendingEventCount==0&&scheduler::stopping()&&!has_timer();
}

void IOManager::insert_at_front(){
    tickle();
}

uint64_t IOManager::next_time(){
    static constexpr uint64_t MAX_TIMEOUT=5000;
    uint64_t t=TimerManager::next_time();
    // 无定时器时也要用有界超时，避免 epoll_wait 永久阻塞——多个调度线程共用一个 epfd 时，
    // 一个线程可能已经把事件处理完，另一个线程却永远等不到唤醒
    if(t==UINT64_MAX){
        return MAX_TIMEOUT;
    }
    return std::min<uint64_t>(t,MAX_TIMEOUT);
}

void IOManager::waitIdle(){
    std::vector<std::function<void()>> cbs;
    std::vector<std::shared_ptr<coroutine>> cos;
    list_expired_cb(cbs,cos);
    for(auto& i:cbs){
        schedule(i);
    }
    for(auto& i:cos){
        schedule(i);
    }
    // 有定时器到期被搬回就绪队列时立即返回，让 run() 的 next_ready() 尽快 resume 它们。
    // 否则这里会带着已空的定时器集合继续阻塞在 epoll_wait（next_time()==UINT64_MAX -> 5000ms），
    // 导致每个“最后一个”定时器唤醒的协程都额外多等约 5 秒。
    if(!cbs.empty()||!cos.empty()){
        return;
    }

    std::shared_ptr<epoll_event[]> epevts(new epoll_event[64]());
    int ms=static_cast<int>(std::min<uint64_t>(next_time(),5000));

    {
        std::lock_guard<std::shared_mutex> lock(m_sh_mtx);
        int ret=epoll_wait(m_epfd,epevts.get(),64,ms);
        if(ret<0){
            if(errno!=EINTR){
                LOG_FMT_ERROR(g_logger,"epoll_wait errno=%d (%s)",errno,strerror(errno));
            }
            return;
        }

        for(int i=0;i<ret;i++){
            epoll_event& epevt=epevts[i];
            if(epevt.data.fd==m_ticklefds[0]){
                uint8_t dummy;
                while(read(m_ticklefds[0],&dummy,1)==1);
                continue;
            }
            FdContext* fd_ctx=(FdContext*)epevt.data.ptr;

            std::lock_guard<std::mutex> lock(fd_ctx->mtx);
            if(epevt.events&(EPOLLERR|EPOLLHUP)){
                epevt.events|=EPOLLIN|EPOLLOUT;
            }
            int real_event=NONE;
            if(epevt.events&EPOLLIN){
                real_event|=READ;
            }
            if(epevt.events&EPOLLOUT){
                real_event|=WRITE;
            }

            if((fd_ctx->ev&real_event)==NONE){
                continue;
            }

            int left_event=(fd_ctx->ev&(~real_event));
            int op=left_event ? EPOLL_CTL_MOD:EPOLL_CTL_DEL;
            epevt.events=EPOLLET|left_event;

            if(epoll_ctl(m_epfd,op,fd_ctx->fd,&epevt)){
                LOG_FMT_ERROR(g_logger,"epoll_ctl(%d, %d, %d, %d); return (%d) (%s)",m_epfd,op,fd_ctx->fd,epevt.events,errno,strerror(errno));
                continue;
            }

            if(real_event&READ&fd_ctx->ev){
                fd_ctx->triggerEvent(READ);
                m_pendingEventCount--;
            }
            if(real_event&WRITE&fd_ctx->ev){
                fd_ctx->triggerEvent(WRITE);
                m_pendingEventCount--;
            }
        }
    }

    // 本次处理后若已进入停止状态（待处理事件清空且无就绪/定时任务），
    // 唤醒其它可能仍阻塞在 epoll_wait 的 idle 线程，让它们也能尽快重查 stopping() 退出
    if(stopping()){
        tickle();
    }
}

} // namespace fox
