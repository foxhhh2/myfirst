#include <memory>
#include "logger.h"

namespace server{

Log::Log(){
    m_root=std::make_shared<Logger>("root",LogLevel::DEBUG);
    m_root->addAppender(std::make_shared<StdoutAppender>());
    m_loggers.emplace("root",m_root);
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
    m_loggers.try_emplace(name,logger);
}

void Log::enmap(const std::string& name,Logger* logger){
    m_loggers.try_emplace(name,std::shared_ptr<Logger>(logger));
}

void Log::demap(const std::string& name){
    m_loggers.erase(name);
}

} // namespace server
