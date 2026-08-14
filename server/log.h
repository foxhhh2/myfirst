#pragma once

#include <stdarg.h>
#include "logger.h"
#include "appender.h"
#include "logevent.h"
#include "formatter.h"
#include "loglevel.h"
#include "logstream.h"

namespace server{

inline std::string format(const char* fmt,...){
    va_list args;
    va_start(args,fmt);
    va_list args2;
    va_copy(args2,args);

    int ret=vsnprintf(nullptr,0,fmt,args2);
    va_end(args2);
    if(ret<0){
        return {};
    }

    std::string buf(ret,'\0');
    ret=vsnprintf(buf.data(),buf.size()+1,fmt,args);
    va_end(args);
    return buf;
}
    
} // namespace server

//=============== 日志宏 ==================================
#define LOG_FMT_LEVEL(logger,level,fmt,...)\
    do{\
        if(level<=logger->getLevel()){\
            logger->log(level,__FILE__,__LINE__,server::format(fmt,##__VA_ARGS__));\
        }\
    }while(0)
#define LOG_FMT_TRACE(logger,fmt,...) LOG_FMT_LEVEL(logger,server::LogLevel::TRACE,fmt,##__VA_ARGS__)
#define LOG_FMT_DEBUG(logger,fmt,...) LOG_FMT_LEVEL(logger,server::LogLevel::DEBUG,fmt,##__VA_ARGS__)
#define LOG_FMT_INFO(logger,fmt,...) LOG_FMT_LEVEL(logger,server::LogLevel::INFO,fmt,##__VA_ARGS__)
#define LOG_FMT_WARN(logger,fmt,...) LOG_FMT_LEVEL(logger,server::LogLevel::WARN,fmt,##__VA_ARGS__)
#define LOG_FMT_ERROR(logger,fmt,...) LOG_FMT_LEVEL(logger,server::LogLevel::ERROR,fmt,##__VA_ARGS__)
#define LOG_FMT_FATAL(logger,fmt,...) LOG_FMT_LEVEL(logger,server::LogLevel::FATAL,fmt,##__VA_ARGS__)
#define LOGGER_ROOT server::Log::GetInstance().root(1)
#define LOGGER(name) server::Log::GetInstance().GetLogger(name,1)

#define LOG_LEVEL(logger,level)\
    server::LogStream(logger,level,__FILE__,__LINE__)
#define LOG_TRACE(logger) LOG_LEVEL(logger,server::LogLevel::TRACE)
#define LOG_DEBUG(logger) LOG_LEVEL(logger,server::LogLevel::DEBUG)
#define LOG_INFO(logger) LOG_LEVEL(logger,server::LogLevel::INFO)
#define LOG_WARN(logger) LOG_LEVEL(logger,server::LogLevel::WARN)
#define LOG_ERROR(logger) LOG_LEVEL(logger,server::LogLevel::ERROR)
#define LOG_FATAL(logger) LOG_LEVEL(logger,server::LogLevel::FATAL)