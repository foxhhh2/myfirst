#include <string_view>
#include <atomic>
#include "server/coroutine.h"
#include "server/scheduler.h"
#include "server/logdefine.h"

namespace fox{

//全局id
static std::atomic<uint64_t> s_coroutine_id=0;
//当前线程正在运行的协程
static thread_local std::shared_ptr<coroutine> t_coroutine=nullptr;

static auto g_logger=LOGGER("system");

void onUnhandledException(std::exception_ptr eptr){
    try{
        std::rethrow_exception(eptr);
    }
    catch(const std::exception& e){
        LOG_ERROR(g_logger) << "coroutine unhandled exception: " << e.what();
    }
    catch(...){
        LOG_ERROR(g_logger) << "coroutine unhandled unknown exception";
    }
}

//======================= coroutine ====================================
std::shared_ptr<coroutine> coroutine::GetThis(){
    return t_coroutine;
}

void coroutine::SetThis(std::shared_ptr<coroutine> co){
    t_coroutine=co;
}

coroutine::coroutine(std::coroutine_handle<> handle,const std::string_view name):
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

uint64_t coroutine::GetId(){
    return t_coroutine ? t_coroutine->getId():0;
}

const char* coroutine::StateToString(state s){
    switch(s){
    case state::INIT:    return "INIT";
    case state::READY:   return "READY";
    case state::RUNNING: return "RUNNING";
    case state::HOLD:    return "HOLD";
    case state::TERM:    return "TERM";
    case state::EXCEPT:  return "EXCEPT";
    }
    return "UNKNOWN";
}

} // namespace fox
