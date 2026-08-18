#pragma once

#include <string>
#include <list>
#include <memory>
#include <unordered_map>
#include "appender.h"
#include "loglevel.h"
#include "logevent.h"

namespace server{

class Logger{
private:
    std::string m_log_name;
    LogLevel m_level;
    std::shared_ptr<Logger> m_root;
    std::list<std::shared_ptr<LogAppender>> m_appenders;

public:
    Logger(const std::string& log_name,LogLevel level=LogLevel::DEBUG):m_log_name(log_name),m_level(level){}

    void addAppender(const std::shared_ptr<LogAppender> appender){
        m_appenders.push_back(appender);
    }

    void delAppender(const std::shared_ptr<LogAppender> appender){
        m_appenders.remove(appender);
    }

    LogLevel getLevel()const{
        return m_level;
    }

    void setLevel(LogLevel level){
        m_level=level;
    }

    const std::string& getName()const{
        return m_log_name;
    }

    void setName(const std::string& name){
        m_log_name=name;
    }

    void clearAppenders(){
        m_appenders.clear();
    }

    void flush(){
        for(auto& i:m_appenders){
            i->flush();
        }
    }

    void log(LogLevel level,const char* file,int line,const std::string& content){
        if(level<=m_level){
            if(!m_appenders.empty()){
                LogEvent event(file,level,line,m_log_name.c_str(),content);
                for(auto& i:m_appenders){
                    i->log(event);
                }
            }
            else if(m_root){
                m_root->log(level,file,line,content);
            }
        }
    }

    void setRoot(std::shared_ptr<Logger> root){
        m_root=root;
    }

    void delRoot(){
        m_root.reset();
    }
};

class Log{
private:
    std::shared_ptr<Logger> m_root;
    std::unordered_map<std::string,std::shared_ptr<Logger>> m_loggers;
    std::mutex mtx;

    Log();

public:
    static Log& GetInstance();

    std::shared_ptr<Logger> root(int);
    Logger* root();
    std::shared_ptr<Logger> GetLogger(const std::string& name,int);
    Logger* GetLogger(const std::string& name);
    void enmap(const std::string& name,std::shared_ptr<Logger> logger);
    void enmap(const std::string& name,Logger* logger);
    void demap(const std::string& name);
};

}   //namespace server