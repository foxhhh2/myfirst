#include <memory>
#include <sys/epoll.h>
#include <cassert>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include "iomanager.h"
#include "logdefine.h"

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
    ev.events=EPOLLIN|EPOLLET;
    ev.data.fd=m_ticklefds[0];
    SetNonblock(m_ticklefds[0]);
    assert(epoll_ctl(m_epfd,EPOLL_CTL_ADD,m_ticklefds[0],&ev)==0);

    // ev.events=EPOLLOUT|EPOLLET;
    // ev.data.fd=m_ticklefds[1];
    // SetNonblock(m_ticklefds[1]);
    // assert(epoll_ctl(m_epfd,EPOLL_CTL_ADD,m_ticklefds[1],&ev)==0);

    contextResize(32);
    start();
}

IOManager::~IOManager(){
    close(m_ticklefds[0]);
    close(m_ticklefds[1]);
    close(m_epfd);

    for(auto& i:m_fdcontexts){
        delete i;
    }
}

int IOManager::addEvent(int fd,event ev,std::function<void()> cb){
    std::shared_lock<std::shared_mutex> sh_lock(m_mtx);
    if(m_fdcontexts.size()<=fd){
        sh_lock.unlock();
        contextResize(static_cast<size_t>(fd*1.5));
    }
    else{
        sh_lock.unlock();
    }

    std::unique_lock<std::shared_mutex> uq_lock(m_mtx);
    FdContext* fd_ctx=m_fdcontexts[fd];
    if(fd_ctx->ev&ev){
        LOG_ERROR(g_logger)<<"addEvent assert fd="<<fd<<" event="<<ev<<" context.event="<<m_fdcontexts[fd]->ev;
        assert(!(fd_ctx->ev&ev));
    }
    
    int op=fd_ctx->ev ? EPOLL_CTL_MOD:EPOLL_CTL_ADD;
    epoll_event evt;
    memset(&evt,0,sizeof(epoll_event));
    evt.events=EPOLLET|fd_ctx->ev|ev;
    evt.data.ptr=fd_ctx;

    if(epoll_ctl(m_epfd,op,fd,&evt)){
        LOG_FMT_ERROR(g_logger,"epoll_ctl(%d, %d, %d, %d); return (%d) (%s)",m_epfd,op,fd,evt.events,errno,strerror(errno));
        return -1;
    }

    m_pendingEventCount++;
    fd_ctx->ev=static_cast<event>(ev|fd_ctx->ev);
    FdContext::EventContext& ev_ctx=fd_ctx->getEventContext(ev);
    assert(!ev_ctx.cb&&!ev_ctx.co&&!ev_ctx.sch);
    ev_ctx.sch=scheduler::GetThis();
    if(cb){
        ev_ctx.cb.swap(cb);
    }
    else{
        ev_ctx.co=std::shared_ptr<coroutine>(coroutine::GetThis());
    }
    return 0;
}

bool IOManager::delEvent(int fd,event ev){
    std::shared_lock<std::shared_mutex> sh_lock(m_mtx);
    if(m_fdcontexts.size()<=fd){
        return false;
    }
    FdContext* fd_ctx=m_fdcontexts[fd];
    sh_lock.unlock();

    std::unique_lock<std::shared_mutex> uq_lock(m_mtx);
    if(!(fd_ctx->ev&ev)){
        return false;
    }
    event new_ev=static_cast<event>(fd_ctx->ev&(~ev));
    int op=new_ev ? EPOLL_CTL_MOD:EPOLL_CTL_DEL;
    epoll_event evt;
    memset(&evt,0,sizeof(epoll_event));
    evt.events=new_ev|EPOLLET;
    evt.data.ptr=fd_ctx;
    if(epoll_ctl(m_epfd,op,fd,&evt)){
        LOG_FMT_ERROR(g_logger,"epoll_ctl(%d, %d, %d, %d); return (%d) (%s)",m_epfd,op,fd,evt.events,errno,strerror(errno));
        return false;
    }

    fd_ctx->ev=new_ev;
    if(fd_ctx->ev&READ&ev){
        FdContext::EventContext& ev_ctx=fd_ctx->getEventContext(READ);
        fd_ctx->resetEventContext(ev_ctx);
        m_pendingEventCount--;
    }
    if(fd_ctx->ev&WRITE&ev){
        FdContext::EventContext& ev_ctx=fd_ctx->getEventContext(WRITE);
        fd_ctx->resetEventContext(ev_ctx);
        m_pendingEventCount--;
    };
    return true;
}

bool IOManager::cancelEvent(int fd,event ev){
    std::shared_lock<std::shared_mutex> sh_lock(m_mtx);
    if(m_fdcontexts.size()<=fd){
        return false;
    }
    FdContext* fd_ctx=m_fdcontexts[fd];
    sh_lock.unlock();

    std::unique_lock<std::shared_mutex> uq_lock(m_mtx);
    if(!(fd_ctx->ev&ev)){
        return false;
    }
    event new_ev=static_cast<event>(fd_ctx->ev&(~ev));
    int op=new_ev ? EPOLL_CTL_MOD:EPOLL_CTL_DEL;
    epoll_event evt;
    memset(&evt,0,sizeof(epoll_event));
    evt.events=new_ev|EPOLLET;
    evt.data.ptr=fd_ctx;
    if(epoll_ctl(m_epfd,op,fd,&evt)){
        LOG_FMT_ERROR(g_logger,"epoll_ctl(%d, %d, %d, %d); return (%d) (%s)",m_epfd,op,fd,evt.events,errno,strerror(errno));
        return false;
    }

    m_pendingEventCount--;
    if(fd_ctx->ev&READ){
        fd_ctx->triggerEvent(READ);
        m_pendingEventCount--;
    }
    if(fd_ctx->ev&WRITE){
        fd_ctx->triggerEvent(WRITE);
        m_pendingEventCount--;
    }
    return true;
}

bool IOManager::cancelAll(int fd){
    std::shared_lock<std::shared_mutex> sh_lock(m_mtx);
    if(m_fdcontexts.size()<=fd){
        return false;
    }
    FdContext* fd_ctx=m_fdcontexts[fd];
    sh_lock.unlock();

    std::unique_lock<std::shared_mutex> uq_lock(m_mtx);
    if(!fd_ctx->ev){
        return false;
    }

    if(epoll_ctl(m_epfd,EPOLL_CTL_DEL,fd,nullptr)){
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
    std::unique_lock<std::shared_mutex> uq_lock(m_mtx);
    size_t presize=m_fdcontexts.size();
    m_fdcontexts.resize(size);
    for(size_t i=presize;i<size;i++){
        if(m_fdcontexts[i]==nullptr){
            m_fdcontexts[i]=new FdContext;
            m_fdcontexts[i]->fd=i;
        }
    }
}

void IOManager::tickle(){
    write(m_ticklefds[1],"T",1);
}

bool IOManager::stopping(){
    return scheduler::stopping()&&m_pendingEventCount==0;
}

void IOManager::idle(){
    std::shared_ptr<epoll_event[]> epevts(new epoll_event[64]());

    while(true){
        if(stopping()){
            LOG_INFO(g_logger)<<"idle stopping exit";
            break;
        }

        int ret=0;
        do{
            static const int MAX_TIMEOUT=5000;
            if((ret=epoll_wait(m_epfd,epevts.get(),64,MAX_TIMEOUT))<0){
                if(errno!=EINTR){
                    break;
                }
            }
        }while(true);

        for(int i=0;i<ret;i++){
            epoll_event& epevt=epevts[i];
            FdContext* fd_ctx=(FdContext*)epevt.data.ptr;
            if(fd_ctx->fd==m_ticklefds[0]){
                uint8_t dummy;
                while(read(m_ticklefds[0],&dummy,1)==1);
                continue;
            }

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
                LOG_FMT_ERROR(g_logger,"epoll_ctl(%d, EPOLL_CTL_DEL, %d, %d); return (%d) (%s)",m_epfd,fd_ctx->fd,fd_ctx->ev,errno,strerror(errno));
                continue;
            }

            if(real_event&READ){
                fd_ctx->triggerEvent(READ);
                m_pendingEventCount--;
            }
            if(real_event&WRITE){
                fd_ctx->triggerEvent(WRITE);
                m_pendingEventCount--;
            }
        }
    }
}

} // namespace fox
