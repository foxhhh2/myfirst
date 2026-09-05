#pragma once

#include <iostream>
#include <chrono>
#include <stdint.h>
#include <sys/syscall.h>
#include <unistd.h>
#include "server/loglevel.h"
#include "server/coroutine.h"

namespace fox{

inline const auto g_program_start=std::chrono::steady_clock::now();
inline uint32_t GetElapse(){
    return static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-g_program_start).count());
}

inline pid_t GetThreadId(){
    thread_local pid_t tid=syscall(SYS_gettid);
    return tid;
}

inline uint64_t GetFiberId(){
    return coroutine::GetId();
}

struct LogEvent{
    const char* m_file;             //文件名
    int32_t m_line=0;               //行号
    uint32_t m_elapse=0;            //程序启动到现在的毫秒数
    LogLevel m_level;               //事件等级
    uint32_t m_threadid=0;          //线程id
    uint64_t m_fiberid=0;           //协程id
    std::chrono::system_clock::time_point m_time;     //时间戳
    std::string m_content;          //日志消息
    const char* m_log_name;         //Logger名

    LogEvent(const char* file,LogLevel level,int32_t line,const char* log_name,const std::string& content):
        m_file(file),
        m_level(level),
        m_line(line),
        m_log_name(log_name),
        m_content(content),
        m_elapse(GetElapse()),
        m_threadid(GetThreadId()),
        m_fiberid(GetFiberId()),
        m_time(std::chrono::system_clock::now()){}
};

} // namespace fox
