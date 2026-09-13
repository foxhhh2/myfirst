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

    const std::string& getName()const noexcept{return m_name;}

    virtual bool stopping();
    virtual void waitIdle();// 无就绪任务时的一次阻塞等待（IOManager 覆写为 epoll_wait）
    virtual void tickle(){} // 唤醒阻塞中的 idle 线程；普通 scheduler 靠 m_cv.notify_all 无需，IOManager 覆写为写管道

    static scheduler* GetThis();
    static void SetThis(scheduler* sch);

private:
    std::mutex m_mtx;
    std::condition_variable m_cv;
    std::vector<std::shared_ptr<Thread>> m_threads;
    std::deque<std::shared_ptr<coroutine>> m_ready;
    std::string m_name;
    size_t m_threadCount;      // 需要额外创建的工作线程数（不含 caller）
    bool m_use_caller;
    bool m_started=false;
    bool m_stopping=false;
    bool m_stopped=false;

    void run();                // 工作线程主循环
    std::shared_ptr<coroutine> next_ready();     // 取下一个就绪协程（非阻塞）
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

} // namespace fox
