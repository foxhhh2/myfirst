#pragma once

#include <coroutine>
#include <string>
#include <memory>
#include <cstdint>
#include <string_view>
#include <functional>

namespace fox{

struct Task{
    class promise_type{
    public:
        Task get_return_object()noexcept{
            return Task(std::coroutine_handle<promise_type>::from_promise(*this));
        }

        std::suspend_always initial_suspend()noexcept{return {};}
        std::suspend_never final_suspend()noexcept{return {};}
        void return_void()noexcept;
        
        void unhandled_exception() noexcept;
    };

    explicit Task(std::coroutine_handle<promise_type> handle)noexcept:m_handle(handle){}
    Task(const Task& other)=delete;
    Task& operator=(const Task& other)=delete;
    Task(Task&& other)noexcept:m_handle(other.m_handle){
        other.m_handle=nullptr;
    }
    Task& operator=(Task&& other)noexcept{
        if(this!=&other){
            if(m_handle){
                m_handle.destroy();
            }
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

    //handle 句柄
    std::coroutine_handle<promise_type> m_handle=nullptr;

private:

};

class coroutine:public std::enable_shared_from_this<coroutine>{
public:
    enum class state:uint8_t {
        INIT,     // 初始（已创建，未入队）
        READY,    // 就绪（在就绪队列里）
        RUNNING,  // 运行中
        HOLD,     // 挂起（在定时器里，如 sleep）
        TERM,     // 正常结束
        EXCEPT,   // 异常结束
    };

    coroutine(std::coroutine_handle<Task::promise_type> handle,const std::string_view name="");
    coroutine(const coroutine& other)=delete;
    coroutine& operator=(const coroutine& other)=delete;
    ~coroutine();

    const std::string& getName()const noexcept{return m_name;}
    uint64_t getId()const noexcept{return m_id;}
    state getState()const noexcept{return m_state;}
    uint64_t getSleepMs()const noexcept{return m_sleepMs;}
    void setName(const std::string_view name)noexcept{m_name=name;}
    void setState(state sta)noexcept{m_state=sta;}
    void setSleepMs(uint64_t sleepMs)noexcept{m_sleepMs=sleepMs;}

    void resume();
    void destroy();
    void release()noexcept{m_handle=nullptr;}   // 协程自然结束时释放句柄（配合 final_suspend=suspend_never）
    void reset();

    static coroutine* GetThis();
    static void SetThis(coroutine* co);
    static uint64_t GetId();
    static const char* StateToString(state s);

private:
    std::string m_name;
    std::coroutine_handle<Task::promise_type> m_handle=nullptr;
    uint64_t m_id=0;
    state m_state;
    uint64_t m_sleepMs = 0;
};

//=========== co_await =========================
struct YieldAwaiter {
    bool await_ready() const noexcept;                      // 无调度器时不挂起
    void await_suspend(std::coroutine_handle<> h) noexcept; // 标记 READY，由调度器入队
    void await_resume() const noexcept {}
};

struct SleepAwaiter {
    uint64_t m_ms;
    explicit SleepAwaiter(uint64_t ms) noexcept : m_ms(ms) {}
    bool await_ready() const noexcept;                      // 无调度器时不挂起
    void await_suspend(std::coroutine_handle<> h) noexcept; // 标记 HOLD + 时长，由调度器入定时器
    void await_resume() const noexcept {}
};
    
} // namespace fox
