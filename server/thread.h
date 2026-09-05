#pragma once

#include <string>
#include <thread>
#include <memory>
#include <functional>
#include <semaphore>
#include "server/log.h"

namespace fox{

class Thread{
public:
    Thread(std::function<void()> cb,const std::string name);
    ~Thread();
    Thread(const Thread& other)=delete;
    Thread& operator=(const Thread& other)=delete;
    Thread(Thread&& other)=delete;
    Thread& operator=(Thread&& other)=delete;

    pid_t getId()const{return m_tid;}
    const std::string& getName()const{return m_name;}
    
    void join();

    static Thread* GetThis();
    static const std::string& GetName();
    static void SetName(const std::string& name);
    void run();

private:
    pid_t m_tid=-1;
    std::thread m_thread;
    std::function<void()> m_cb;
    std::string m_name;
};
    
} // namespace fox
