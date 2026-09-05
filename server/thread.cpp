#include "server/thread.h"
#include "server/log.h"

namespace fox{

static thread_local Thread* t_thread=nullptr;
static thread_local std::string t_therad_name="UNKNOW";
static std::shared_ptr<Logger> g_logger=LOGGER("system");

Thread* Thread::GetThis(){
    return t_thread;
}

const std::string& Thread::GetName(){
    return t_therad_name;
}

void Thread::SetName(const std::string& name){
    if(t_thread){
        t_thread->m_name=name;
    }
    t_therad_name=name;
}
 
Thread::Thread(std::function<void()> cb,const std::string name){
    if(name.empty()){
        m_name="UNKNOW";
    }
    else{
        m_name=name;
    }
    m_cb=cb;
    try{
        m_thread=std::thread(&Thread::run,this);
    }
    catch(const std::system_error& e){
        LOG_ERROR(g_logger)<<"thread create fail: "<<e.what()<<" name: "<<name;
    }
}

Thread::~Thread(){
    if(m_thread.joinable()){
        m_thread.join();
    }
}

void Thread::join(){
    if(m_thread.joinable()){
        try{
            m_thread.join();
        }
        catch(const std::system_error& e){
            LOG_ERROR(g_logger)<<"thread join fail: "<<e.what()<<" name: "<<m_name;
            throw std::logic_error("thread join error");
        }
    }
}

void Thread::run(){
    t_thread=this;
    t_thread->m_tid=GetThreadId();
    SetName(m_name);
    pthread_setname_np(pthread_self(),m_name.substr(0,15).c_str());

    std::function<void()> cb;
    cb.swap(m_cb);
    cb();
}
   
} // namespace fox
