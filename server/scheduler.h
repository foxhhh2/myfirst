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
    void schedule(Task&& task, int thread = -1);            // 调度一个已创建的 Task
    void schedule(std::function<void()> cb, int thread = -1); // 调度普通可调用对象
    void scheduleTimer(std::shared_ptr<coroutine> co, uint64_t ms);      // 把协程挂到定时器队列

    const std::string& getName()const noexcept{return m_name;}

    virtual void tickle();
    virtual bool stopping();
    virtual uint64_t nextIdleTimeout();       // 下次 idle 等待的毫秒数；UINT64_MAX=无限
    virtual void waitIdle(uint64_t timeoutMs);// 无就绪任务时的一次阻塞等待（IOManager 覆写为 epoll_wait）

    static scheduler* GetThis();
    static void SetThis(scheduler* sch);

    // ---- co_await 入口 ----
    static YieldAwaiter Yield() { return YieldAwaiter{}; }
    static SleepAwaiter Sleep(uint64_t ms) { return SleepAwaiter{ms}; }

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

    Task idleLoop();           // idle 协程：无就绪任务时负责等待工作到来
    void run();                // 工作线程主循环
    std::shared_ptr<coroutine> next();     // 取下一个就绪协程（非阻塞）
};

} // namespace fox
