#pragma once

#include <string>

namespace server{
    
enum class LogLevel{
    OFF   = 0,     // 关闭全部日志
    FATAL = 100,   // 致命错误，程序可能无法继续
    ERROR = 200,   // 错误
    WARN  = 300,   // 警告
    INFO  = 400,   // 一般信息（默认级别）
    DEBUG = 500,   // 调试信息
    TRACE = 600,   // 最细粒度追踪
    ALL   = 700,   // 开启全部日志
};

inline const char* ToString(LogLevel level){
    switch (level){
    case LogLevel::FATAL:
        return "FATAL";
        break;
    case LogLevel::ERROR:
        return "ERROR";
        break;
    case LogLevel::WARN:
        return "WARN";
        break;
    case LogLevel::INFO:
        return "INFO";
        break;
    case LogLevel::DEBUG:
        return "DEBUG";
        break;
    default:
        return "?";
        break;
    }
}

// 字符串 -> 级别（用于解析配置），不区分大小写；无法识别时返回 Level::ALL
inline LogLevel fromString(const std::string& s) {
    std::string u;
    u.reserve(s.size());
    for (char c : s) u.push_back(toupper(c));

    if (u == "OFF")   return LogLevel::OFF;
    if (u == "FATAL") return LogLevel::FATAL;
    if (u == "ERROR") return LogLevel::ERROR;
    if (u == "WARN" || u == "WARNING") return LogLevel::WARN;
    if (u == "INFO")  return LogLevel::INFO;
    if (u == "DEBUG") return LogLevel::DEBUG;
    if (u == "TRACE") return LogLevel::TRACE;
    if (u == "ALL")   return LogLevel::ALL;
    return LogLevel::ALL;
}

} // namespace server
