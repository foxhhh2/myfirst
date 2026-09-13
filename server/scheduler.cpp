#include <chrono>
#include <cstdint>
#include "server/scheduler.h"
#include "server/logdefine.h"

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
}

void scheduler::stop(){
    {
        std::unique_lock<std::mutex> lock(m_mtx);
        if(m_stopped){
            return;
        }
        m_stopping=true;
        m_cv.notify_all();
        tickle();
        if(m_use_caller){
            lock.unlock();
            run();
        }
    }
    for(auto& i:m_threads){
        i->join();
    }
    m_stopped=true;
}

void scheduler::run(){
    SetThis(this);

    while(true){
        std::shared_ptr<coroutine> nco=next_ready();
        if(!nco){
            if(stopping()){
                tickle();   // 唤醒仍阻塞在 epoll_wait 的其它线程，避免它们等满 5s 超时拖慢 stop()
                return;
            }
            waitIdle();
            continue;
        }
        nco->setState(coroutine::state::RUNNING);
        coroutine::SetThis(nco);
        nco->resume();
        coroutine::SetThis(nullptr);
    }
}

std::shared_ptr<coroutine> scheduler::next_ready(){
    std::unique_lock<std::mutex> lock(m_mtx);
    auto now=std::chrono::steady_clock::now();
    if(!m_ready.empty()){
        auto co=m_ready.front();
        m_ready.pop_front();
        return co;
    }
    return nullptr;
}

bool scheduler::stopping(){
    std::lock_guard<std::mutex> lock(m_mtx);
    return m_stopping&&m_ready.empty();
}

void scheduler::waitIdle(){
    std::unique_lock<std::mutex> uq_lock(m_mtx);
    m_cv.wait(uq_lock,[this](){return !m_ready.empty()||m_stopping;});
}

void scheduler::schedule(std::shared_ptr<coroutine> co, int thread){
    if(!co){
        return;
    }
    co->setState(coroutine::state::READY);
    std::lock_guard<std::mutex> lock(m_mtx);
    m_ready.push_back(std::move(co));
    m_cv.notify_one();
}

void scheduler::schedule(Task<>&& task, int thread){
    auto h=task.m_handle;
    task.m_handle=nullptr;  // 所有权交给 coroutine，避免 Task 析构时二次 destroy
    if(h){
        schedule(std::make_shared<coroutine>(h),thread);
    }
}

void scheduler::schedule(std::function<void()> cb, int thread){
    Task<> t=Task<>::ToTask(std::move(cb));
    schedule(std::move(t),thread);
}

} // namespace fox
