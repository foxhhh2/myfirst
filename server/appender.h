#pragma once

#include <memory>
#include <mutex>
#include <fstream>
#include "server/logevent.h"
#include "server/formatter.h"

namespace fox{

#define DEFALUT_PATH "/home/fox/code/server/server.log"

class LogAppender{
protected:
    std::mutex mtx;
    std::shared_ptr<Formatter> m_formatter;
    LogAppender():m_formatter(std::make_shared<Formatter>()){}
    LogAppender(int):m_formatter(std::make_shared<Formatter>(1)){}
    LogAppender(const std::string& pattern):m_formatter(std::make_shared<Formatter>(pattern)){}
    LogAppender(int,const std::string& pattern):m_formatter(std::make_shared<Formatter>(pattern,1)){}

public:
    virtual ~LogAppender()=default;

    virtual void log(const LogEvent& event){
        logline(m_formatter->format(event));
    }
    virtual void logline(const std::string& line)=0;
    virtual void flush()=0;

    bool setFormatter(std::shared_ptr<Formatter> formatter){
        std::lock_guard<std::mutex> lock(mtx);
        if(formatter->error()){
            formatter->parse();
        }
        if(formatter->error()){
            return false;
        }
        m_formatter=formatter;
        return true;
    }

    bool setPattern(const std::string& pattern){
        {
            std::lock_guard<std::mutex> lock(mtx);
            m_formatter->setPattern(pattern);
        }
        return !m_formatter->error();
    }

    const std::shared_ptr<Formatter> getFormatter(){
        std::lock_guard<std::mutex> lock(mtx);
        return m_formatter ? m_formatter:nullptr;
    }
};

class StdoutAppender:public LogAppender{
private:
    LogLevel m_level=LogLevel::DEBUG;

public:
    StdoutAppender(int);
    StdoutAppender(LogLevel level=LogLevel::DEBUG);
    StdoutAppender(int,LogLevel level);
    StdoutAppender(const std::string& pattern);
    StdoutAppender(int,const std::string& pattern);
    StdoutAppender(LogLevel level,const std::string& pattern);
    StdoutAppender(int,LogLevel level,const std::string& pattern);

    void logline(const std::string& line)override;
    void flush()override;
};

class FileAppender:public LogAppender{
private:
    LogLevel m_level=LogLevel::INFO;
    std::string m_file=DEFALUT_PATH;
    std::ofstream m_of;
    bool auto_flush=false;
    bool m_isError=false;

public:
    FileAppender(int);
    FileAppender(LogLevel level=LogLevel::INFO);
    FileAppender(int,LogLevel level);
    FileAppender(LogLevel level,const std::string& file);
    FileAppender(int,LogLevel level,const std::string& file);
    FileAppender(LogLevel level,const std::string& file,const std::string& pattern);
    FileAppender(int,LogLevel level,const std::string& file,const std::string& pattern);
    FileAppender(const std::string& pattern);
    FileAppender(int,const std::string& pattern);
    ~FileAppender();

    void logline(const std::string& line)override;
    void flush()override;
    void autoflush();
    void closeAuto();
    bool reopen();
    bool error();
    bool setFile(const std::string& file);
};
    
} // namespace fox
