#pragma once

#include <vector>
#include <string_view>
#include <functional>
#include <memory>
#include <shared_mutex>
#include <atomic>
#include <fcntl.h>
#include <assert.h>
#include "server/scheduler.h"
#include "server/timer.h"

namespace fox{

class IOManager:public scheduler,public TimerManager{
public:
    enum event:uint8_t{
        NONE=0,
        READ=1,
        WRITE=4
    };

    IOManager(size_t threads,bool use_caller=true,const std::string_view name="");
    ~IOManager();

    //-1:fail 0:success 1:repeat event
    int addEvent(int fd,event ev,std::function<void()> cb=nullptr);
    int addEvent(int fd,event ev,std::shared_ptr<coroutine> co);
    int addEvent(int fd,event ev,Task<>&& t);
    bool delEvent(int fd,event ev);
    bool cancelEvent(int fd,event ev);
    bool cancelAll(int fd);
    void contextResize(size_t size);
    
    static IOManager* GetThis();

protected:
    void tickle() override;
    
    bool stopping()override;
    void waitIdle()override;
    void insert_at_front()override;
    uint64_t next_time()override;

private:
    struct FdContext{
        struct EventContext{
            scheduler* sch=nullptr;
            std::shared_ptr<coroutine> co;
            std::function<void()> cb;
        };

        int fd;
        EventContext read;
        EventContext write;
        event ev=event::NONE;
        std::mutex mtx;

        EventContext* getEventContext(event _ev){
            switch(_ev){
            case READ:
                return &read;
                break;
            case WRITE:
                return &write;
                break;
            default:
                return nullptr;
            }
        }

        void resetEventContext(EventContext& ev_ctx){
            ev_ctx.cb=nullptr;
            ev_ctx.co.reset();
            ev_ctx.sch=nullptr;
        }

        void triggerEvent(const event& _ev){
            ev=static_cast<event>(ev&(~_ev));
            EventContext* ev_ctx=getEventContext(_ev);
            if(ev_ctx->cb){
                ev_ctx->sch->schedule(ev_ctx->cb);
            }
            else if(ev_ctx->co){
                ev_ctx->sch->schedule(ev_ctx->co);
            }
            ev_ctx->sch=nullptr;
        }
    };

    int m_epfd=0;
    int m_ticklefds[2];
    std::atomic<size_t> m_pendingEventCount{0};
    std::shared_mutex m_sh_mtx;
    std::vector<FdContext*> m_fdcontexts;
};

// template<class T=void>
// struct IOWaiter{
//     int fd;
//     IOManager::event ev;

//     bool await_ready()const noexcept{return false;}
//     void await_suspend(std::coroutine_handle<typename Task<T>::promise_type> h)noexcept{
//         IOManager::GetThis()->addEvent(fd,ev);
//     }
//     void await_resume()const noexcept{}
// };
// template<>
// struct IOWaiter<void>{
//     int fd;
//     IOManager::event ev;

//     bool await_ready()const noexcept{return false;}
//     void await_suspend(std::coroutine_handle<> h)noexcept{
//         IOManager::GetThis()->addEvent(fd,ev);
//     }
//     void await_resume()const noexcept{}
// };
struct IOWaiter{
    int fd;
    IOManager::event ev;

    bool await_ready()const noexcept{return false;}
    void await_suspend(std::coroutine_handle<> h)noexcept{
        IOManager::GetThis()->addEvent(fd,ev);
    }
    void await_resume()const noexcept{}
};

struct IOWaiterTimeout{
    int fd;
    IOManager::event ev;
    uint64_t ms=5000;
    std::shared_ptr<coroutine> co=coroutine::GetThis();
    std::atomic<bool> is_timeout{false};

    bool await_ready()const noexcept{return false;}
    void await_suspend(std::coroutine_handle<> h)noexcept{
        auto timer=TimerManager::GetThis()->addTimer(ms,false,[this](){
            if(IOManager::GetThis()->delEvent(fd,ev)){
                is_timeout=true;
                scheduler::GetThis()->schedule(co);
            }
        });
        IOManager::GetThis()->addEvent(fd,ev,[m_timer=timer,this](){
            m_timer->cancel();
            is_timeout=false;
            scheduler::GetThis()->schedule(co);
        });
    }
    bool await_resume()const noexcept{return !is_timeout;}
};

} // namespace fox
