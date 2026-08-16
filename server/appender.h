#pragma once

#include <memory>
#include <mutex>
#include <fstream>
#include "logevent.h"
#include "formatter.h"

namespace server{

inline const char* DEFALUT_PATH="/home/fox/code/server/server.log";

class LogAppender{
protected:
    LogLevel m_level;
    std::mutex mtx;
    std::shared_ptr<Formatter> m_formatter;
    LogAppender(LogLevel level):m_formatter(std::make_shared<Formatter>()),m_level(level){}

public:
    virtual ~LogAppender()=default;

    virtual void log(const LogEvent& event){
        logline(m_formatter->format(event));
    }
    virtual void logline(const std::string& line)=0;
    virtual void flush()=0;

    void setFormatter(std::shared_ptr<Formatter> formatter){
        m_formatter=formatter;
    }

    const std::shared_ptr<Formatter> getFormatter()const{
        return m_formatter;
    }
};

class StdoutAppender:public LogAppender{
public:
    StdoutAppender(LogLevel level=LogLevel::DEBUG);

    void logline(const std::string& line)override;
    void flush()override;
};

class FileAppender:public LogAppender{
private:
    std::string m_file;
    std::ofstream m_of;
    bool auto_flush=false;

public:
    FileAppender(LogLevel level=LogLevel::INFO,std::string file=DEFALUT_PATH);
    ~FileAppender();

    void logline(const std::string& line)override;
    void flush()override;
    void autoflush();
    void closeAuto();
    bool reopen();
};
    
} // namespace server
