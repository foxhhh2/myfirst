#pragma once

#include <vector>
#include <deque>
#include <map>
#include <string_view>
#include <mutex>
#include <condition_variable>
#include <memory>
#include <chrono>
#include <string>
#include "server/coroutine.h"
#include "server/thread.h"

namespace fox{

// =====================================================================
// Scheduler：N:M 协程调度器（对应 sylar 的 Scheduler）
// 维护一个就绪队列 + 一个定时器（按到期时间排序），由若干工作线程共同消费。
// - use_caller = true ：调用线程也作为调度线程参与（start 少建一个线程，
//                        stop 时由调用线程 drain 剩余工作）。
// - use_caller = false：全部由独立工作线程调度，调用线程只负责 start/stop。
// =====================================================================

class scheduler{
public:
    scheduler(size_t threads=1,bool use_caller=true,const std::string_view name="");
    scheduler(const scheduler&) = delete;
    scheduler& operator=(const scheduler&) = delete;
    ~scheduler();

    void start();
    void stop();

    // ---- 调度入口 ----
    void schedule(std::shared_ptr<coroutine> co, int thread = -1);      // 调度一个协程单元
    void schedule(Task<>&& task, int thread = -1);          // 调度一个已创建的 Task
    void schedule(std::function<void()> cb, int thread = -1); // 调度普通可调用对象
    void scheduleTimer(std::shared_ptr<coroutine> co, uint64_t ms);      // 把协程挂到定时器队列

    const std::string& getName()const noexcept{return m_name;}

    virtual void tickle();
    virtual bool stopping();
    virtual uint64_t nextIdleTimeout();       // 下次 idle 等待的毫秒数；UINT64_MAX=无限
    virtual void waitIdle(uint64_t timeoutMs);// 无就绪任务时的一次阻塞等待（IOManager 覆写为 epoll_wait）

    static scheduler* GetThis();
    static void SetThis(scheduler* sch);

private:
    std::mutex m_mtx;
    std::condition_variable m_cv;
    std::vector<std::shared_ptr<Thread>> m_threads;
    std::deque<std::shared_ptr<coroutine>> m_ready;
    std::multimap<std::chrono::steady_clock::time_point,std::shared_ptr<coroutine>> m_timers;
    std::string m_name;
    size_t m_threadCount;      // 需要额外创建的工作线程数（不含 caller）
    bool m_use_caller;
    bool m_started=false;
    bool m_stopping=false;
    bool m_stopped=false;

    Task<> idleLoop();         // idle 协程：无就绪任务时负责等待工作到来
    void run();                // 工作线程主循环
    std::shared_ptr<coroutine> next();     // 取下一个就绪协程（非阻塞）
};

//=========== co_await 入口（Yield / Sleep） =========================
// template<class T=void>
// struct YieldAwaiter{
//     bool await_ready()const noexcept{return !scheduler::GetThis();}
//     void await_suspend(std::coroutine_handle<typename Task<T>::promise_type> h)noexcept{
//         scheduler::GetThis()->schedule(h.promise().self);
//     }
//     void await_resume()const noexcept{}
// };
// template<>
// struct YieldAwaiter<void>{
//     bool await_ready()const noexcept{return !scheduler::GetThis();}
//     bool await_suspend(std::coroutine_handle<> h)noexcept{
//         if(auto co=coroutine::GetThis();co){
//             scheduler::GetThis()->schedule(coroutine::GetThis());
//             return true;
//         }
//         return false;
//     }
//     void await_resume()const noexcept{}
// };
struct YieldAwaiter{
    bool await_ready()const noexcept{return !scheduler::GetThis();}
    bool await_suspend(std::coroutine_handle<> h)noexcept{
        if(auto co=coroutine::GetThis();co){
            scheduler::GetThis()->schedule(coroutine::GetThis());
            return true;
        }
        return false;
    }
    void await_resume()const noexcept{}
};

// template<class T=void>
// struct SleepAwaiter{
//     uint64_t m_ms;
//     explicit SleepAwaiter(uint64_t ms)noexcept:m_ms(ms){}
//     bool await_ready()const noexcept{return !scheduler::GetThis();}
//     bool await_suspend(std::coroutine_handle<typename Task<T>::promise_type> h)noexcept{
//         scheduler::GetThis()->scheduleTimer(h.promise().self,m_ms);
//     }
//     void await_resume()const noexcept{}
// };
// template<>
// struct SleepAwaiter<void>{
//     uint64_t m_ms;
//     explicit SleepAwaiter(uint64_t ms)noexcept:m_ms(ms){}
//     bool await_ready()const noexcept{return !scheduler::GetThis();}
//     bool await_suspend(std::coroutine_handle<> h)noexcept{
//         if(auto co=coroutine::GetThis();co){
//             scheduler::GetThis()->scheduleTimer(co,m_ms);
//             return true;
//         }
//         return false;
//     }
//     void await_resume()const noexcept{}
// };
struct SleepAwaiter{
    uint64_t m_ms;
    explicit SleepAwaiter(uint64_t ms)noexcept:m_ms(ms){}
    bool await_ready()const noexcept{return !scheduler::GetThis();}
    bool await_suspend(std::coroutine_handle<> h)noexcept{
        if(auto co=coroutine::GetThis();co){
            scheduler::GetThis()->scheduleTimer(co,m_ms);
            return true;
        }
        return false;
    }
    void await_resume()const noexcept{}
};

} // namespace fox
