#pragma once

#include <memory>
#include <chrono>
#include <functional>
#include <set>
#include "server/thread.h"
#include "server/scheduler.h"

namespace fox{

class TimerManager;

class Timer:public std::enable_shared_from_this<Timer>{
friend TimerManager;
public:
    bool cancel();
    bool refresh();
    bool reset(uint64_t ms,bool from_now);

private:
    Timer(uint64_t ms,bool recurring,TimerManager* manager,std::function<void()> cb=nullptr):
        m_recurring(recurring),
        m_ms(ms),
        m_cb(cb),
        m_manager(manager),
        m_next(std::chrono::steady_clock::now()+m_ms){
        if(!cb){
            m_co=coroutine::GetThis();
        }
    }

    bool m_recurring=false;                                     //是否循环
    std::chrono::milliseconds m_ms;                             //执行周期
    std::chrono::steady_clock::time_point m_next;               //精确执行时间
    std::function<void()> m_cb;
    std::shared_ptr<coroutine> m_co;
    TimerManager* m_manager=nullptr;

    struct comparator{
        bool operator()(const std::shared_ptr<Timer>& lhs,const std::shared_ptr<Timer>& rhs)const{
            if(lhs->m_next!=rhs->m_next){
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

    std::shared_ptr<Timer> addTimer(uint64_t ms,bool recurring=false,std::function<void()> cb=nullptr);
    std::shared_ptr<Timer> addCondtionTimer(uint64_t ms,std::weak_ptr<void> weak_cond,bool recurring=false,std::function<void()> cb=nullptr);

    void list_expired_cb(std::vector<std::function<void()>>& cbs,std::vector<std::shared_ptr<coroutine>>& cos);

    static TimerManager* GetThis(){return dynamic_cast<TimerManager*>(scheduler::GetThis());}
 
protected:
    bool has_timer();

    virtual void insert_at_front()=0;
    virtual uint64_t next_time();

private:
    std::shared_mutex m_sh_mtx;
    std::set<std::shared_ptr<Timer>,Timer::comparator> m_timers;
    bool m_tickled=false;

    static void on_timer(std::weak_ptr<void> weak_cond,std::function<void()> cb){
        if(weak_cond.lock()){
            cb();
        }
    }
};

struct SleepAwaiter{
    uint64_t ms=0;

    bool await_ready(){return !TimerManager::GetThis();}
    bool await_suspend(std::coroutine_handle<> h){
        if(auto co=coroutine::GetThis();co){
            TimerManager::GetThis()->addTimer(ms);
            return true;
        }
        return false;
    }
    void await_resume(){}
};

} // namespace fox
