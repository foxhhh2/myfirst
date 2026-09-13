#include "timer.h"

namespace fox{

//================================== Timer ==================================
bool Timer::cancel(){
    if(m_cb||m_co){
        std::shared_ptr<Timer> self=shared_from_this();
        m_cb=nullptr;
        m_co=nullptr;
        std::lock_guard<std::shared_mutex> lock(m_manager->m_sh_mtx);
        return !!m_manager->m_timers.erase(self);
    }
    return false;
}

bool Timer::refresh(){
    if(m_cb||m_co){
        std::shared_ptr<Timer> self=shared_from_this();
        std::lock_guard<std::shared_mutex> lock(m_manager->m_sh_mtx);
        if(auto node=m_manager->m_timers.extract(self);node){
            m_next=m_ms+std::chrono::steady_clock::now();
            return m_manager->m_timers.insert(std::move(node)).inserted;
        }
    }
    return false;
}

bool Timer::reset(uint64_t ms,bool from_now){
    if(!m_cb&&!m_co){
        return false;
    }
    if(ms==m_ms.count()&&from_now==false){
        return true;
    }
    std::shared_ptr<Timer> self=shared_from_this();
    std::unique_lock<std::shared_mutex> uq_lock(m_manager->m_sh_mtx);
    if(m_manager->m_timers.erase(self)){
        if(from_now){
            m_ms=std::chrono::milliseconds(ms);
            m_next=m_ms+std::chrono::steady_clock::now();
        }
        else{
            m_next-=m_ms;
            m_ms=std::chrono::milliseconds(ms);
            m_next+=m_ms;
        }
        const auto& ret=m_manager->m_timers.insert(self);
        if(ret.second&&ret.first==m_manager->m_timers.begin()){
            uq_lock.unlock();
            m_manager->insert_at_front();
        }
        return ret.second;
    }
    return false;
}

//=============================== TimerManager ===============================
TimerManager::TimerManager(){}

std::shared_ptr<Timer> TimerManager::addTimer(uint64_t ms,bool recurring,std::function<void()> cb){
    bool is_front;
    std::shared_ptr<Timer> ret(new Timer(ms,recurring,this,cb));
    {
        std::lock_guard<std::shared_mutex> lock(m_sh_mtx);
        auto it=m_timers.insert(ret).first;
        is_front=it==m_timers.begin()&&!m_tickled;
        if(is_front){
            m_tickled=true;
        }
    }
    if(is_front){
        insert_at_front();
    }
    return ret;
}

std::shared_ptr<Timer> TimerManager::addCondtionTimer(uint64_t ms,std::weak_ptr<void> weak_cond,bool recurring,std::function<void()> cb){
    return addTimer(ms,recurring,std::bind(&TimerManager::on_timer,weak_cond,cb));
}

uint64_t TimerManager::next_time(){
    std::chrono::steady_clock::time_point now=std::chrono::steady_clock::now();
    std::shared_lock<std::shared_mutex> sh_lock(m_sh_mtx);
    m_tickled=false;
    if(m_timers.empty()){
        return UINT64_MAX;
    }
    const std::shared_ptr<Timer>& ntimer=*m_timers.begin();
    if(now>=ntimer->m_next){
        return 0;
    }
    return std::chrono::duration_cast<std::chrono::milliseconds>(ntimer->m_next-now).count();
}

bool TimerManager::has_timer(){
    std::shared_lock<std::shared_mutex> sh_lock(m_sh_mtx);
    return !m_timers.empty();
}

void TimerManager::list_expired_cb(std::vector<std::function<void()>>& cbs,std::vector<std::shared_ptr<coroutine>>& cos){
    std::chrono::steady_clock::time_point now=std::chrono::steady_clock::now();
    std::unique_lock<std::shared_mutex> uq_lock(m_sh_mtx);
    while(m_timers.empty()==false){
        const std::shared_ptr<Timer>& front=*m_timers.begin();
        if(now>=front->m_next){
            if(front->m_recurring){
                front->m_next=front->m_ms+std::chrono::steady_clock::now();
                m_timers.insert(front);
                continue;
            }
            else if(front->m_cb){
                cbs.push_back(front->m_cb);
            }
            else{
                cos.push_back(front->m_co);
            }
            m_timers.erase(m_timers.begin());
        }
        else{
            break;
        }
    }
}
    
} // namespace fox
