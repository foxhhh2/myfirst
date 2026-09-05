#pragma once

#include <iostream>
#include <memory>
#include <numeric>
#include "server/config.h"
#include "server/loglevel.h"
#include "server/logdefine.h"
#include "server/formatter.h"
#include "server/appender.h"

namespace fox{

struct LogAppenderDefine{
    int type=0;     //1: stdout 2: file
    LogLevel level=LogLevel::DEBUG;
    std::string format=DEFALUT_PATTERN;
    std::string file="";

    bool operator==(const LogAppenderDefine& other)const{
        return type==other.type&&level==other.level&&format==other.format&&file==other.file;
    }
};

struct LogDefine{
    std::string log_name;
    std::string map_name;
    std::vector<LogAppenderDefine> appenders;
    LogLevel level=LogLevel::DEBUG;

    bool operator==(const LogDefine& other)const{
        return log_name==other.log_name&&level==other.level&&appenders==other.appenders;
    }
    bool operator<(const LogDefine& other)const{
        return log_name<other.log_name;
    }
};
    
} // namespace fox

// namespace std{

// template<>
// class hash<::fox::LogDefine>{
// public:
//     size_t operator()(const ::fox::LogDefine& lg)const noexcept{
//         size_t h1=hash<string>()(lg.log_name);
//         return h1;
//     }
// };
   
// } // namespace std

namespace fox{

template<>
class BasicCast<LogDefine>{
public:
    LogDefine operator()(const YAML::Node& str);
    YAML::Node operator()(const LogDefine& lgd);
};

inline std::shared_ptr<ConfigVar<std::set<LogDefine>>> g_log_define=
    Config::Lookup<std::set<LogDefine>>("logs",std::set<LogDefine>{{"root","root",{{1}}}}," logs config");

struct LogIniter{
    LogIniter();
};

inline LogIniter __log_init;

} // namespace fox
