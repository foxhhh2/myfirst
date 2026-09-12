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
    Timer(uint64_t ms,std::function<void()> cb,bool recurring,TimerManager* manager):
        m_recurring(recurring),
        m_ms(ms),
        m_cb(cb),
        m_manager(manager),
        m_next(std::chrono::steady_clock::now()+m_ms){}

    bool m_recurring=false;                                     //是否循环
    std::chrono::steady_clock::duration m_ms;                   //执行周期
    std::chrono::steady_clock::time_point m_next;               //精确执行时间
    std::function<void()> m_cb;
    TimerManager* m_manager=nullptr;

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

protected:
    virtual void insert_at_front()=0;

private:
    std::shared_mutex m_sh_mtx;
    std::set<std::shared_ptr<Timer>,Timer::comparator> m_timers;

    static void on_timer(std::weak_ptr<void> weak_cond,std::function<void()> cb){
        if(weak_cond.lock()){
            cb();
        }
    }
};
    
} // namespace fox
