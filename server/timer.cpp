#include "timer.h"

namespace fox{

TimerManager::TimerManager(){

}

std::shared_ptr<Timer> TimerManager::addTimer(uint64_t ms,std::function<void()> cb,bool recurring=false){

}

std::shared_ptr<Timer> TimerManager::addCondtionTimer(uint64_t ms,std::function<void()> cb,
                std::weak_ptr<void> weak_cond,bool recurring=false){
    
}
    
} // namespace fox
