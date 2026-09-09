#pragma once

#include <coroutine>
#include <string>
#include <memory>
#include <cstdint>
#include <string_view>
#include <functional>
#include <utility>
#include <exception>

namespace fox{

// =====================================================================
// coroutine：调度器持有的"协程单元"（类型擦除，不关心返回值类型）。
// 只负责 resume/destroy/状态/命名；返回值的存取由 Task<T> 的 awaiter 完成。
// =====================================================================
class coroutine:public std::enable_shared_from_this<coroutine>{
public:
    enum class state:uint8_t{
        INIT,     // 初始（已创建，未入队）
        READY,    // 就绪（在就绪队列里）
        RUNNING,  // 运行中
        HOLD,     // 挂起（在定时器里，如 sleep）
        TERM,     // 正常结束
        EXCEPT,   // 异常结束
    };

    coroutine(std::coroutine_handle<> handle,const std::string_view name="");
    coroutine(const coroutine&)=delete;
    coroutine& operator=(const coroutine&)=delete;
    ~coroutine();

    std::coroutine_handle<> getHandle()const{return m_handle;}
    const std::string& getName()const noexcept{return m_name;}
    uint64_t getId()const noexcept{return m_id;}
    state getState()const noexcept{return m_state;}
    uint64_t getSleepMs()const noexcept{return m_sleepMs;}
    void setName(const std::string_view name)noexcept{m_name=name;}
    void setState(state sta)noexcept{m_state=sta;}
    void setSleepMs(uint64_t sleepMs)noexcept{m_sleepMs=sleepMs;}

    void resume();
    void destroy();
    void release()noexcept{m_handle=nullptr;}
    void reset();

    static std::shared_ptr<coroutine> GetThis();
    static void SetThis(std::shared_ptr<coroutine> co);
    static uint64_t GetId();
    static const char* StateToString(state s);

private:
    std::string m_name;
    std::coroutine_handle<> m_handle=nullptr;
    uint64_t m_id=0;
    state m_state;
    uint64_t m_sleepMs=0;
};

// 记录协程未捕获异常（实现在 coroutine.cpp，避免头文件依赖日志宏）
void onUnhandledException(std::exception_ptr eptr);

// =====================================================================
// Task<T>：可 co_await 的、带返回值的协程（用于 IO 函数，如 recv/read/recv_request）。
//   - initial_suspend = suspend_always：惰性，co_await 时才通过对称转移启动
//   - final_suspend   = FinalAwaiter ：完成后对称转移回等待者，帧由运行时回收
// Task<void> 有单独特化（见下），作为被调度器调度的"工作单元"。
// =====================================================================
template<class T=void>
struct Task{
    struct promise_type{
        T value{};                                  // 返回值
        std::exception_ptr m_exception;             // 未捕获异常
        std::shared_ptr<coroutine> continuation;    // 等待本 Task 完成的外层协程

        Task get_return_object()noexcept{
            return Task{std::coroutine_handle<promise_type>::from_promise(*this)};
        }
        std::suspend_always initial_suspend()noexcept{return {};}

        struct FinalAwaiter{
            bool await_ready()noexcept{return false;}
            std::coroutine_handle<> await_suspend(std::coroutine_handle<promise_type> h)noexcept{
                if(h.promise().continuation){
                    return h.promise().continuation->getHandle();   // 对称转移回等待者，帧由运行时回收
                }
                return std::noop_coroutine();
            }
            void await_resume()noexcept{}
        };

        FinalAwaiter final_suspend()noexcept{return {};}

        void return_value(T _value)noexcept{
            value=std::move(_value);
        }
        void unhandled_exception()noexcept{
            m_exception=std::current_exception();
        }
    };

    explicit Task(std::coroutine_handle<promise_type> handle)noexcept:m_handle(handle){}
    Task(const Task&)=delete;
    Task& operator=(const Task&)=delete;
    Task(Task&& other)noexcept:m_handle(other.m_handle){other.m_handle=nullptr;}
    Task& operator=(Task&& other)noexcept{
        if(this!=&other){
            if(m_handle) m_handle.destroy();
            m_handle=other.m_handle;
            other.m_handle=nullptr;
        }
        return *this;
    }
    ~Task(){
        if(m_handle){
            m_handle.destroy();
        }
    }

private:
    // co_await task（右值：co_await f() 场景）
    struct TaskAwaiter{
        std::coroutine_handle<promise_type> handle;

        bool await_ready()noexcept{return !handle||handle.done();}
        std::coroutine_handle<> await_suspend(std::coroutine_handle<> h)noexcept{
            handle.promise().continuation=coroutine::GetThis();
            coroutine::SetThis(std::make_shared<coroutine>(handle));
            return handle;   // 对称转移启动 Task
        }
        T await_resume(){
            if(handle.promise().m_exception){
                std::rethrow_exception(handle.promise().m_exception);
            }
            return std::move(handle.promise().value);
        }

        ~TaskAwaiter(){
            std::shared_ptr<coroutine> save=coroutine::GetThis();
            coroutine::SetThis(handle.promise().continuation);
            save->destroy();
        }
    };

public:
    TaskAwaiter operator co_await()&&noexcept{
        return TaskAwaiter{std::exchange(m_handle,nullptr)};
    }

    std::coroutine_handle<promise_type> m_handle=nullptr;
};

// =====================================================================
// Task<void> 特化：被调度器调度的"工作单元"（idleLoop / handle_client / 回调）。
//   - final_suspend = suspend_never：自然结束时帧自动销毁
//   - return_void 里 release() 释放句柄，避免 coroutine 二次 destroy
// =====================================================================
template<>
struct Task<void>{
    struct promise_type{
        std::shared_ptr<coroutine> continuation;
        std::exception_ptr m_exception;

        Task get_return_object()noexcept{
            return Task{std::coroutine_handle<promise_type>::from_promise(*this)};
        }
        std::suspend_always initial_suspend()noexcept{return {};}

        struct FinalAwaiter{
            bool await_ready()noexcept{return false;}
            std::coroutine_handle<> await_suspend(std::coroutine_handle<promise_type> h)noexcept{
                if(h.promise().continuation){
                    return h.promise().continuation->getHandle();   // 对称转移回等待者，帧由运行时回收
                }
                return std::noop_coroutine();
            }
            void await_resume()noexcept{}
        };

        FinalAwaiter final_suspend()noexcept{return {};}
        void return_void()noexcept{}
        void unhandled_exception()noexcept{
            m_exception=std::current_exception();
            onUnhandledException(std::current_exception());
        }
    };

    explicit Task(std::coroutine_handle<promise_type> handle)noexcept:m_handle(handle){}
    Task(const Task&)=delete;
    Task& operator=(const Task&)=delete;
    Task(Task&& other)noexcept:m_handle(other.m_handle){other.m_handle=nullptr;}
    Task& operator=(Task&& other)noexcept{
        if(this!=&other){
            if(m_handle) m_handle.destroy();
            m_handle=other.m_handle;
            other.m_handle=nullptr;
        }
        return *this;
    }
    ~Task(){
        if(m_handle){
            m_handle.destroy();
        }
    }

    static Task ToTask(std::function<void()> cb){
        cb();
        co_return;
    }

private:
    struct TaskAwaiter{
        std::coroutine_handle<promise_type> handle;

        bool await_ready()noexcept{return !handle||handle.done();}
        std::coroutine_handle<> await_suspend(std::coroutine_handle<> h)noexcept{
            handle.promise().continuation=coroutine::GetThis();
            coroutine::SetThis(std::make_shared<coroutine>(handle));
            return handle;
        }
        void await_resume(){}

        ~TaskAwaiter(){
            std::shared_ptr<coroutine> save=coroutine::GetThis();
            coroutine::SetThis(handle.promise().continuation);
            save->destroy();
        }
    };

public:
    TaskAwaiter operator co_await(){
        return TaskAwaiter{std::exchange(m_handle,nullptr)};
    }

    std::coroutine_handle<promise_type> m_handle=nullptr;
};

} // namespace fox
