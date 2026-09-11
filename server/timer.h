#pragma once

#include <memory>
#include <chrono>
#include <functional>
#include <set>
#include "server/thread.h"

namespace fox{

class TimerManager;

class Timer:public std::enable_shared_from_this<Timer>{
friend TimerManager;
public:

private:
    Timer(uint64_t ms,std::function<void()> cb,bool recurring,TimerManager* manager);

    bool m_recurring=false;         //是否循环
    uint64_t m_ms=0;                //执行周期
    uint64_t m_next=0;              //精确执行时间

    struct comparator{
        bool operator()(const std::shared_ptr<Timer>& lhs,const std::shared_ptr<Timer>& rhs)const{
            if(lhs->m_next!=lhs->m_next){
                return lhs->m_next<rhs->m_next;
            }
            return lhs.get()<rhs.get();
        }
    };
};

class TimerManager{
friend Timer;
public:
    TimerManager();
    virtual ~TimerManager()=default;

    std::shared_ptr<Timer> addTimer(uint64_t ms,std::function<void()> cb,bool recurring=false);
    std::shared_ptr<Timer> addCondtionTimer(uint64_t ms,std::function<void()> cb,
        std::weak_ptr<void> weak_cond,bool recurring=false);

private:
    std::shared_mutex m_sh_mtx;
    std::set<std::shared_ptr<Timer>,Timer::comparator> m_timers;
};
    
} // namespace fox
