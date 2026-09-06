#include <string_view>
#include "server/coroutine.h"
#include "server/scheduler.h"
#include "server/logdefine.h"

#include <atomic>

namespace fox{

//全局id
static std::atomic<uint64_t> s_coroutine_id=0;
//当前线程正在运行的协程
static thread_local coroutine* t_coroutine = nullptr;

//==================== Task =================================
void Task::promise_type::return_void()noexcept{
    // final_suspend=suspend_never：协程自然结束时帧会被自动销毁，这里先释放句柄避免二次销毁
    if(t_coroutine){
        t_coroutine->release();
    }
}

void Task::promise_type::unhandled_exception()noexcept{
    if(t_coroutine){
        t_coroutine->release();
    }
    static auto g_logger=LOGGER("system");
    try {
        std::rethrow_exception(std::current_exception());
    }
    catch (const std::exception& e){
        LOG_ERROR(g_logger) << "coroutine unhandled exception: " << e.what();
    }
    catch (...){
        LOG_ERROR(g_logger) << "coroutine unhandled unknown exception";
    }
}

//======================= coroutine ====================================
coroutine::coroutine(std::coroutine_handle<Task::promise_type> handle,const std::string_view name):
    m_handle(handle),
    m_name(name.empty() ? "UNKNOWN":name),
    m_state(coroutine::state::INIT),
    m_id(++s_coroutine_id){}

coroutine::~coroutine(){
    destroy();
}

void coroutine::resume(){
    if(m_handle){
        m_handle.resume();
    }
}

void coroutine::destroy(){
    if(m_handle){
        m_handle.destroy();
        m_handle=nullptr;
    }
}

void coroutine::reset(){
    m_handle=nullptr;
    m_id=0;
    m_sleepMs=0;
}

coroutine* coroutine::GetThis(){
    return t_coroutine;
}

void coroutine::SetThis(coroutine* co){
    t_coroutine=co;
}

uint64_t coroutine::GetId(){
    return t_coroutine ? t_coroutine->getId():0;
}

const char* coroutine::StateToString(state s) {
    switch (s) {
    case state::INIT:    return "INIT";
    case state::READY:   return "READY";
    case state::RUNNING: return "RUNNING";
    case state::HOLD:    return "HOLD";
    case state::TERM:    return "TERM";
    case state::EXCEPT:  return "EXCEPT";
    }
    return "UNKNOWN";
}

//====================== co_await ============================
bool YieldAwaiter::await_ready() const noexcept{
    return !coroutine::GetThis();
}

void YieldAwaiter::await_suspend(std::coroutine_handle<> h) noexcept{
    // 直接把自己重新入队，调度器无需再根据状态分发
    if(auto co=coroutine::GetThis();co){
        scheduler::GetThis()->schedule(co->shared_from_this());
    }
    else{
        h.resume();  // 防御分支：不在调度器上下文时直接继续
    }
}

bool SleepAwaiter::await_ready() const noexcept{
    return !coroutine::GetThis();
}

void SleepAwaiter::await_suspend(std::coroutine_handle<> h) noexcept{
    if(auto co=coroutine::GetThis();co){
        scheduler::GetThis()->scheduleTimer(co->shared_from_this(), m_ms);
    }
    else{
        h.resume();  // 防御分支：不在调度器上下文时直接继续
    }
}
    
} // namespace fox
