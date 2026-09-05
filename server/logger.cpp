#include <memory>
#include "server/logger.h"

namespace fox{

Log::Log(){
    m_root=std::make_shared<Logger>("root",LogLevel::DEBUG);
    m_root->addAppender(std::make_shared<StdoutAppender>());
    m_loggers.emplace("root",m_root);
    m_root->setRoot(nullptr);
}

Log& Log::GetInstance(){
    static Log log;
    return log;
}

std::shared_ptr<Logger> Log::root(int){
    return m_root;
}

Logger* Log::root(){
    return m_root.get();
}

std::shared_ptr<Logger> Log::GetLogger(const std::string& name,int){
    std::lock_guard<std::mutex> lock(mtx);
    auto it=m_loggers.find(name);
    if(it!=m_loggers.end()){
        return it->second;
    }
    auto lg=std::make_shared<Logger>(name);
    lg->setRoot(m_root);
    m_loggers.emplace(name,lg);
    return lg;
}

Logger* Log::GetLogger(const std::string& name){
    std::lock_guard<std::mutex> lock(mtx);
    auto it=m_loggers.find(name);
    if(it!=m_loggers.end()){
        return it->second.get();
    }
    auto lg=std::make_shared<Logger>(name);
    lg->setRoot(m_root);
    m_loggers.emplace(name,lg);
    return lg.get();
}

void Log::enmap(const std::string& name,std::shared_ptr<Logger> logger){
    std::lock_guard<std::mutex> lock(mtx);
    m_loggers.try_emplace(name,logger);
}

void Log::enmap(const std::string& name,Logger* logger){
    std::lock_guard<std::mutex> lock(mtx);
    m_loggers.try_emplace(name,std::shared_ptr<Logger>(logger));
}

void Log::demap(const std::string& name){
    std::lock_guard<std::mutex> lock(mtx);
    auto it=m_loggers.find(name);
    if(it!=m_loggers.end()){
        if(it->first!="root"){
            m_loggers.erase(it);
        }
    }
}

} // namespace fox
