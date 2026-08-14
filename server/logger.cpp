#include "logger.h"

namespace server{

Log::Log(){
    m_root=std::make_shared<Logger>("root",LogLevel::DEBUG);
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
    if(it==m_loggers.end()){
        return m_root;
    }
    return it->second;
}

Logger* Log::GetLogger(const std::string& name){
    auto it=m_loggers.find(name);
    if(it==m_loggers.end()){
        return m_root.get();
    }
    return it->second.get();
}

void Log::enmap(const std::string& name,std::shared_ptr<Logger> logger){
    m_loggers.try_emplace(name,logger);
}

void Log::enmap(const std::string& name,Logger* logger){
    m_loggers.try_emplace(name,std::shared_ptr<Logger>(logger));
}
    
} // namespace server
