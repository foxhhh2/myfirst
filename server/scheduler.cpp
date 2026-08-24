#include <chrono>
#include "scheduler.h"
#include "logdefine.h"

namespace fox{

static thread_local scheduler* t_scheduler = nullptr;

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
    if(m_stopped){
        return;
    }
    {
        std::lock_guard<std::mutex> lock(m_mtx);
        m_stopping=true;
    }
    m_cv.notify_all();
    if(m_use_caller){
        run();
    }
    for(auto& i:m_threads){
        i->join();
    }
    m_stopped=true;
}

void scheduler::run(){
    SetThis(this);
    while(true){
        auto nco=next();
        if(!nco){
            return;
        }
        nco->setState(coroutine::state::RUNNING);
        nco->SetThis(nco.get());
        nco->resume();
        nco->SetThis(nullptr);

        switch(nco->getState()){
        case coroutine::state::TERM:
        case coroutine::state::EXCEPT:
            nco->destroy();
            break;
        case coroutine::state::READY:{
            std::lock_guard<std::mutex> lock(m_mtx);
            m_ready.push_back(nco);
            break;
        }
        case coroutine::state::HOLD:{
            auto deadline=std::chrono::steady_clock::now()+std::chrono::milliseconds(nco->getSleepMs());
            std::lock_guard<std::mutex> lock(m_mtx);
            m_timers.emplace(deadline,nco);
            break;
        }
        default:
            break;
        }
    }
}

std::shared_ptr<coroutine> scheduler::next(){
    std::unique_lock<std::mutex> lock(m_mtx);
    while(true){
        auto now=std::chrono::steady_clock::now();
        // 只把「已到期」的定时器协程搬回就绪队列（<= now），并正确按迭代器删除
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

        if(m_stopping&&m_timers.empty()){
            return nullptr;
        }

        if(!m_timers.empty()){
            m_cv.wait_until(lock,m_timers.begin()->first);
        }
        else{
            // 谓词必须包含 m_ready，否则 schedule() 入队后 worker 会继续睡、任务卡死
            m_cv.wait(lock,[this](){return m_stopping||!m_ready.empty()||!m_timers.empty();});
        }
    }
}

void scheduler::schedule(std::shared_ptr<coroutine> co, int thread){
    if(co){
        std::lock_guard<std::mutex> lock(m_mtx);
        co->setState(coroutine::state::READY);
        m_ready.push_back(std::move(co));
    }
    else{
        return;
    }
    m_cv.notify_one();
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
