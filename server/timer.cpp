#include "timer.h"

namespace fox{

TimerManager::TimerManager(){

}

std::shared_ptr<Timer> TimerManager::addTimer(uint64_t ms,std::function<void()> cb,bool recurring){
    bool is_front;
    std::shared_ptr<Timer> ret=std::make_shared<Timer>(ms,cb,recurring,this);
    {
        std::lock_guard<std::shared_mutex> lock(m_sh_mtx);
        auto it=m_timers.insert(ret).first;
        is_front=it==m_timers.begin();
    }
    if(is_front){
        insert_at_front();
    }
    return ret;
}

std::shared_ptr<Timer> TimerManager::addCondtionTimer(uint64_t ms,std::function<void()> cb,
                std::weak_ptr<void> weak_cond,bool recurring){
    return addTimer(ms,std::bind(&TimerManager::on_timer,weak_cond,cb),recurring);
}
    
} // namespace fox
