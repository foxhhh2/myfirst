#pragma once

#include <vector>
#include <map>
#include <string>
#include <list>
#include <memory>
#include <fstream>
#include <mutex>
#include <stdint.h>
#include <chrono>
#include <sys/syscall.h>
#include <unistd.h>
#include <stdarg.h>

class Logger;

//日志级别
class LogLevel{
public:
    enum Level{
        DEBUG=1,
        INFO=2,
        WARN=3,
        ERROR=4,
        FATAL=5
    };

    static const char* ToString(Level level);
};

//日志事件
class LogEvent{
private:
    const char* m_file;             //文件名
    int32_t m_line=0;               //行号
    uint32_t m_elapse=0;            //程序启动到现在的毫秒数
    LogLevel::Level m_level;        //事件等级
    uint32_t m_threadid=0;          //线程id
    uint64_t m_fiberid=0;           //协程id
    uint64_t m_time=0;              //时间戳
    std::stringstream m_content;    
    std::string m_loggername;       

public:
    typedef std::shared_ptr<LogEvent> ptr;
    LogEvent(const char* file,LogLevel::Level level,int32_t line,uint32_t elapse,uint32_t threadid,uint64_t fiberid,uint64_t time,std::string loggername,const std::string& content);
    LogEvent(const char* file,LogLevel::Level level,int32_t line,uint32_t elapse,uint32_t threadid,uint64_t fiberid,uint64_t time,std::string loggername);

    const char* getFile()const;
    int32_t getLine()const;
    uint32_t getElapse()const;
    LogLevel::Level getLevel()const;
    uint32_t getThreadid()const;
    uint32_t getFiberid()const;
    uint64_t getTime()const;
    std::string getContent()const;
    const std::string& getLoggerName()const;

    std::stringstream& SS();

    void format(const char* fmt,...);
};

//LogEvent包装器 RAII自动输出
class LogEventWrap{
private:
    LogEvent::ptr m_event;
    std::shared_ptr<Logger> m_logger;

public:
    typedef std::shared_ptr<LogEventWrap> ptr;
    LogEventWrap(LogEvent::ptr event,std::shared_ptr<Logger> logger);
    ~LogEventWrap();

    template<typename T>
    std::stringstream& operator<<(const T& data){
        std::stringstream* ss=&m_event->SS();
        (*ss)<<data;
        return *ss;
    }

    std::stringstream& SS(){
        return m_event->SS();
    }
};

//日志格式器
class Formatter{
public:
    class FormatItem{
    public:
        typedef std::shared_ptr<FormatItem> ptr;
        virtual ~FormatItem()=default;

        virtual void format(std::ostream& os,LogEvent::ptr event)=0;

        template<typename T>
        static Formatter::FormatItem::ptr createItem(const std::string& str){
            return std::make_shared<T>(str);
        }
    };

private:
    void init();

    std::vector<FormatItem::ptr> m_items;
    std::string m_pattern;

public:
    typedef std::shared_ptr<Formatter> ptr;
    Formatter(const std::string& pattern);

    std::string format(LogEvent::ptr event);
};

//日志输出文件
class LogAppender{
protected:
    LogLevel::Level m_level;
    Formatter::ptr m_formatter;

public:
    typedef std::shared_ptr<LogAppender> ptr;
    LogAppender(LogLevel::Level level=LogLevel::Level::DEBUG,Formatter::ptr formatter=nullptr);
    virtual ~LogAppender()=default;

    virtual void log(LogEvent::ptr event)=0;

    void setFormatter(Formatter::ptr formatter);
    Formatter::ptr getFormatter()const;

    void setLevel(LogLevel::Level level);
    LogLevel::Level getLevel()const;
};

//日志输出器
class Logger{
private:
    std::string m_name;                         //日志名称
    LogLevel::Level m_level;                    //日志级别，满足日志级别才会被输出
    std::list<LogAppender::ptr> m_appenders;    //appender集合
    Formatter::ptr m_defaultFormatter;

public:
    typedef std::shared_ptr<Logger> ptr;
    Logger(LogLevel::Level level=LogLevel::Level::DEBUG,const std::string& name="root");
    Logger(const std::string& fmt,LogLevel::Level level=LogLevel::Level::DEBUG,const std::string& name="root");
    Logger(const Formatter::ptr& fmt,LogLevel::Level level=LogLevel::Level::DEBUG,const std::string& name="root");
    Logger(Formatter::ptr&& fmt,LogLevel::Level level=LogLevel::Level::DEBUG,const std::string& name="root");

    void AddAppender(LogAppender::ptr appender);
    void DelAppender(LogAppender::ptr appender);
    LogLevel::Level getLevel()const;
    void setLevel(LogLevel::Level level);

    const std::string& getName()const;

    void log(LogEvent::ptr event);

    Logger& operator<<(const std::string& str);
};

//=============== LogAppender 子类==================
//输出到控制台
class StdoutLogAppender:public LogAppender{
public:
    typedef std::shared_ptr<StdoutLogAppender> ptr;
    StdoutLogAppender(const StdoutLogAppender& other)=delete;
    StdoutLogAppender& operator=(const StdoutLogAppender& other)=delete;
    StdoutLogAppender(StdoutLogAppender&& other)=delete;
    StdoutLogAppender& operator=(StdoutLogAppender&& other)=delete;

    static StdoutLogAppender::ptr getInstance();
    void log(LogEvent::ptr event)override;

private:
    StdoutLogAppender(LogLevel::Level level=LogLevel::Level::DEBUG);
    
    std::mutex mtx;
};

//输出到日志文件
class FileLogAppender:public LogAppender{
private:
    std::string m_filename;
    std::ofstream m_ofilestream;
    bool m_haserror=false;
    std::mutex mtx;

public:
    typedef std::shared_ptr<FileLogAppender> ptr;
    FileLogAppender(LogLevel::Level level=LogLevel::Level::WARN,const std::string& filename="./server.log");
    FileLogAppender(const FileLogAppender& other)=delete;
    FileLogAppender& operator=(const FileLogAppender& other)=delete;
    FileLogAppender(FileLogAppender&& other)=delete;
    FileLogAppender& operator=(FileLogAppender&& other)=delete;

    void log(LogEvent::ptr event)override;
    bool setFile(const std::string& filename);
    bool reopen();
};

//=================== FormatItem 子类 ==============================
class MessageFormatItem:public Formatter::FormatItem{
public:
    MessageFormatItem(const std::string& str){}
    void format(std::ostream& os,LogEvent::ptr event)override;
};

class LevelFormatItem:public Formatter::FormatItem{
public:
    LevelFormatItem(const std::string& str){}
    void format(std::ostream& os,LogEvent::ptr event)override;
};

class ElapseFormatItem:public Formatter::FormatItem{
public:
    ElapseFormatItem(const std::string& str){}
    void format(std::ostream& os,LogEvent::ptr event)override;
};

class NameFormatItem:public Formatter::FormatItem{
public:
    NameFormatItem(const std::string& str){}
    void format(std::ostream& os,LogEvent::ptr event)override;
};

class ThreadFormatItem:public Formatter::FormatItem{
public:
    ThreadFormatItem(const std::string& str){}
    void format(std::ostream& os,LogEvent::ptr event)override;
};

class FiberFormatItem:public Formatter::FormatItem{
public:
    FiberFormatItem(const std::string& str){}
    void format(std::ostream& os,LogEvent::ptr event)override;
};

class DateTimeFormatItem:public Formatter::FormatItem{
private:
    std::string m_fmt;

public:
    DateTimeFormatItem(const std::string& date);

    void format(std::ostream& os,LogEvent::ptr event)override;
};

class FileFormatItem:public Formatter::FormatItem{
public:
    FileFormatItem(const std::string& str){}
    void format(std::ostream& os,LogEvent::ptr event)override;
};

class LineFormatItem:public Formatter::FormatItem{
public:
    LineFormatItem(const std::string& str){}
    void format(std::ostream& os,LogEvent::ptr event)override;
};

class NewLineFormatItem:public Formatter::FormatItem{
public:
    NewLineFormatItem(const std::string& str){}
    void format(std::ostream& os,LogEvent::ptr event)override;
};

class TabFormatItem:public Formatter::FormatItem{
public:
    TabFormatItem(const std::string& str){}
    void format(std::ostream& os,LogEvent::ptr event)override;
};

class StringFormatItem:public Formatter::FormatItem{
private:
    std::string m_string;

public:
    StringFormatItem(const std::string& str);

    void format(std::ostream& os,LogEvent::ptr event)override;
};

//============= 日志管理 =====================================
class Log{
private:
    Log();

    std::map<std::string,Logger::ptr> m_loggers;
    Logger::ptr m_root;

public:
    Logger::ptr getLogger(const std::string& name,int);
    Logger& getLogger(const std::string& name);
    Logger::ptr getRoot(int);
    Logger& getRoot();
    void init();

    static Log* getInstance();
};

//========================== 日志宏 ==============================
inline const auto g_program_start=std::chrono::steady_clock::now();
inline uint32_t GetElapse(){
    return static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-g_program_start).count());
}

inline uint32_t GetThreadId(){
    return static_cast<uint32_t>(syscall(SYS_gettid));
}

inline uint64_t GetFiberId(){
    return 0;
}

#define LOG_FMT_LEVEL(logger,level,fmt,...)\
    do{\
        if(logger->getLevel()<=level){\
            LogEvent::ptr event(std::make_shared<LogEvent>(__FILE__,level,__LINE__,GetElapse(),GetThreadId(),GetFiberId(),time(nullptr),logger->getName()));\
            event->format(fmt,##__VA_ARGS__);\
            logger->log(event);\
        }\
    }while(0)
#define LOG_FMT_DEBUG(logger,fmt,...) LOG_FMT_LEVEL(logger,LogLevel::Level::DEBUG,fmt,##__VA_ARGS__)
#define LOG_FMT_INFO(logger,fmt,...) LOG_FMT_LEVEL(logger,LogLevel::Level::INFO,fmt,##__VA_ARGS__)
#define LOG_FMT_WARN(logger,fmt,...) LOG_FMT_LEVEL(logger,LogLevel::Level::WARN,fmt,##__VA_ARGS__)
#define LOG_FMT_ERROR(logger,fmt,...) LOG_FMT_LEVEL(logger,LogLevel::Level::ERROR,fmt,##__VA_ARGS__)
#define LOG_FMT_FATAL(logger,fmt,...) LOG_FMT_LEVEL(logger,LogLevel::Level::FATAL,fmt,##__VA_ARGS__)

#define LOG_LEVEL(logger,level)\
    for(int i=0;i<1;i++)\
        if(logger->getLevel()<=level)\
            LogEventWrap(std::make_shared<LogEvent>(__FILE__,level,__LINE__,GetElapse(),GetThreadId(),GetFiberId(),time(nullptr),logger->getName()),logger).SS()
#define LOG_DEBUG(logger) LOG_LEVEL(logger,LogLevel::Level::DEBUG)
#define LOG_INFO(logger) LOG_LEVEL(logger,LogLevel::Level::INFO)
#define LOG_WARN(logger) LOG_LEVEL(logger,LogLevel::Level::WARN)
#define LOG_ERROR(logger) LOG_LEVEL(logger,LogLevel::Level::ERROR)
#define LOG_FATAL(logger) LOG_LEVEL(logger,LogLevel::Level::FATAL)
#define LOG_ROOT Log::getInstance()->getRoot(1)
