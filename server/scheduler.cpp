#include <chrono>
#include <cstdint>
#include "scheduler.h"
#include "logdefine.h"
#include "hook.h"

namespace fox{

static thread_local scheduler* t_scheduler = nullptr;
static std::shared_ptr<Logger> g_logger=LOGGER("system");

scheduler* scheduler::GetThis(){
    return t_scheduler;
}

void scheduler::SetThis(scheduler* sch){
    t_scheduler=sch;
}

scheduler::scheduler(size_t threads,bool use_caller,const std::string_view name):
    m_threadCount(threads),
    m_use_caller(use_caller),
    m_name(name.empty() ? "scheduler":name){
    if(m_use_caller&&m_threadCount>0){
        m_threadCount--;
    }
}

scheduler::~scheduler(){
    if(!m_stopped){
        stop();
    }
}

void scheduler::start(){
    std::lock_guard<std::mutex> lock(m_mtx);
    if(m_started){
        return;
    }
    m_started=true;
    for(int i=0;i<m_threadCount;i++){
        m_threads.emplace_back(std::make_shared<Thread>([this](){run();},m_name+'-'+std::to_string(i)));
    }
    SetThis(this);
}

void scheduler::stop(){
    if(m_stopped){
        return;
    }
    {
        std::lock_guard<std::mutex> lock(m_mtx);
        m_stopping=true;
    }
    m_cv.notify_all();
    tickle();                 // 唤醒阻塞在 epoll_wait 里的 idle 协程，让其退出
    if(m_use_caller){
        run();
    }
    for(auto& i:m_threads){
        i->join();
    }
    m_stopped=true;
}

// idle 协程：无就绪任务时由 run() 复用。等待一次工作，再让出给调度器。
Task scheduler::idleLoop(){
    while(true){
        if(stopping()){
            co_return;
        }
        waitIdle(nextIdleTimeout());
        // 仅挂起让出调度器（让 run() 先跑就绪任务），不重新入队——保证 idle 协程线程私有，
        // 避免被其它工作线程从共享就绪队列里捞走并 resume，造成跨线程 use-after-free
        co_await std::suspend_always{};
    }
}

void scheduler::run(){
    set_hook_enable(true);
    SetThis(this);
    // 每个调度线程各自持有自己的 idle 协程（避免多线程共用同一个协程）
    Task idleTask=idleLoop();
    auto idleCo=std::make_shared<coroutine>(idleTask.m_handle);
    idleTask.m_handle=nullptr;

    while(true){
        auto nco=next();
        if(!nco){
            if(stopping()){
                return;
            }
            nco=idleCo;
        }
        nco->setState(coroutine::state::RUNNING);
        nco->SetThis(nco.get());
        nco->resume();
        nco->SetThis(nullptr);
    }
}

std::shared_ptr<coroutine> scheduler::next(){
    std::unique_lock<std::mutex> lock(m_mtx);
    auto now=std::chrono::steady_clock::now();
    // 把已到期定时器搬回就绪队列
    while(!m_timers.empty()&&m_timers.begin()->first<=now){
        auto co=m_timers.begin()->second;
        m_timers.erase(m_timers.begin());
        co->setState(coroutine::state::READY);
        m_ready.push_back(std::move(co));
    }
    if(!m_ready.empty()){
        auto co=m_ready.front();
        m_ready.pop_front();
        return co;
    }
    return nullptr;
}

void scheduler::tickle(){
    m_cv.notify_one();
}

bool scheduler::stopping(){
    std::lock_guard<std::mutex> lock(m_mtx);
    return m_stopping&&m_ready.empty()&&m_timers.empty();
}

uint64_t scheduler::nextIdleTimeout(){
    std::lock_guard<std::mutex> lock(m_mtx);
    // 停止中：给一个短暂超时，让阻塞在 epoll_wait 里的 idle 线程定期醒来重查 stopping()。
    // IOManager 的 waitIdle 只能靠 tickle 或超时唤醒，notify_all 对它无效，
    // 多个调度线程共用一个 epfd 时单次 tickle 又可能只唤醒其中一个线程，故必须轮询兜底。
    if(m_stopping){
        return 100;
    }
    if(m_timers.empty()){
        return UINT64_MAX;
    }
    auto now=std::chrono::steady_clock::now();
    auto d=m_timers.begin()->first;
    if(d<=now){
        return 0;
    }
    return std::chrono::duration_cast<std::chrono::milliseconds>(d-now).count();
}

void scheduler::waitIdle(uint64_t timeoutMs){
    std::unique_lock<std::mutex> lock(m_mtx);
    if(timeoutMs==UINT64_MAX){
        m_cv.wait(lock,[this](){return m_stopping||!m_ready.empty()||!m_timers.empty();});
    }
    else{
        auto deadline=std::chrono::steady_clock::now()+std::chrono::milliseconds(timeoutMs);
        m_cv.wait_until(lock,deadline,[this,deadline](){
            if(m_stopping||!m_ready.empty()||m_timers.empty()){
                return true;
            }
            return m_timers.begin()->first!=deadline;  // 队头变化（插入了更早的定时器）
        });
    }
}

void scheduler::schedule(std::shared_ptr<coroutine> co, int thread){
    // if(m_stopping){
    //     LOG_FMT_INFO(g_logger,"this scheduler: %p has stopped",GetThis());
    //     return;
    // }
    if(!co){
        return;
    }
    std::lock_guard<std::mutex> lock(m_mtx);
    co->setState(coroutine::state::READY);
    m_ready.push_back(std::move(co));
    tickle();
}

void scheduler::scheduleTimer(std::shared_ptr<coroutine> co, uint64_t ms){
    // if(m_stopping){
    //     LOG_FMT_INFO(g_logger,"this scheduler: %p has stopped",GetThis());
    //     return;
    // }
    if(!co){
        return;
    }
    auto deadline=std::chrono::steady_clock::now()+std::chrono::milliseconds(ms);
    std::lock_guard<std::mutex> lock(m_mtx);
    co->setState(coroutine::state::HOLD);
    m_timers.emplace(deadline,std::move(co));
    tickle();
}

void scheduler::schedule(Task&& task, int thread){
    auto h=task.m_handle;
    task.m_handle=nullptr;  // 所有权交给 coroutine，避免 Task 析构时二次 destroy
    if(h){
        schedule(std::make_shared<coroutine>(h),thread);
    }
}

void scheduler::schedule(std::function<void()> cb, int thread){
    Task t=Task::ToTask(std::move(cb));
    schedule(std::move(t),thread);
}

} // namespace fox
