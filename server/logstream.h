#pragma once

#include "server/logger.h"
#include "server/loglevel.h"
#include <memory>
#include <sstream>

namespace fox{

class LogStream{
private:
    std::shared_ptr<Logger> m_logger;
    LogLevel m_level;
    const char* m_file;
    int m_line;
    std::ostringstream m_oss;

public:
    LogStream(std::shared_ptr<Logger> logger,LogLevel level,const char* file,int line):
        m_logger(logger),
        m_file(file),
        m_level(level),
        m_line(line){}
    ~LogStream(){
        if(m_logger){
            m_logger->log(m_level,m_file,m_line,m_oss.str());
        }
    }

    template<typename T>
    LogStream& operator<<(const T& data){
        m_oss<<data;
        return *this;
    }
};
    
} // namespace fox
