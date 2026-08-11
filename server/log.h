#pragma once

#include <vector>
#include <string>
#include <list>
#include <memory>
#include <fstream>
#include <stdint.h>

class LogLevel;
class Logger;

//日志事件
class LogEvent{
private:
    std::string m_file;             //文件名
    int32_t m_line=0;               //行号
    uint32_t m_elapse=0;            //程序启动到现在的毫秒数
    //LogLevel::Level m_level;      //事件等级
    uint32_t m_threadid=0;          //线程id
    uint32_t m_fiberid=0;           //协程id
    uint64_t m_time=0;              //时间戳
    std::string m_content;          

public:
    typedef std::shared_ptr<LogEvent> ptr;
    LogEvent(const std::string file,int32_t line,uint32_t elapse,uint32_t threadid,uint16_t fiberid,uint64_t time,const std::string& content);

    const std::string& getFile()const;
    int32_t getLine()const;
    uint32_t getElapse();
    // LogLevel::Level getLevel()const;
    uint32_t getThreadid()const;
    uint32_t getFiberid()const;
    uint64_t getTime()const;
    const std::string getContent()const;

};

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

//日志格式器
class Formatter{
public:
    class FormatItem{
    public:
        typedef std::shared_ptr<FormatItem> ptr;
        virtual ~FormatItem()=default;

        virtual void format(std::ostream& os,std::shared_ptr<Logger> logger,LogLevel::Level level,LogEvent::ptr event)=0;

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

    std::string format(std::shared_ptr<Logger> logger,LogLevel::Level level,LogEvent::ptr event);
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

    virtual void log(std::shared_ptr<Logger> logger,LogLevel::Level level,LogEvent::ptr event)=0;

    void setFormatter(Formatter::ptr formatter);
    Formatter::ptr getFormatter()const;
};

//日志输出器
class Logger:public std::enable_shared_from_this<Logger>{
private:
    std::string m_name;                         //日志名称
    LogLevel::Level m_level;                    //日志级别，满足日志级别才会被输出
    std::list<LogAppender::ptr> m_appenders;    //appender集合
    Formatter::ptr m_formatter;

    void log(LogLevel::Level level,LogEvent::ptr event);

public:
    typedef std::shared_ptr<Logger> ptr;
    Logger(const std::string& name="root",LogLevel::Level level=LogLevel::Level::DEBUG);
    Logger(const std::string& fmt,const std::string& name="root",LogLevel::Level level=LogLevel::Level::DEBUG);
    Logger(const Formatter::ptr& fmt,const std::string& name="root",LogLevel::Level level=LogLevel::Level::DEBUG);
    Logger(Formatter::ptr&& fmt,const std::string& name="root",LogLevel::Level level=LogLevel::Level::DEBUG);

    void debug(LogEvent::ptr event);
    void info(LogEvent::ptr event);
    void warn(LogEvent::ptr event);
    void error(LogEvent::ptr event);
    void fatal(LogEvent::ptr event);

    void AddAppender(LogAppender::ptr appender);
    void DelAppender(LogAppender::ptr appender);
    LogLevel::Level getLevel()const;
    void setLevel(LogLevel::Level level);

    const std::string getName();
};

//=============== LogAppender 子类==================
//输出到控制台
class StdoutLogAppender:public LogAppender{
public:
    typedef std::shared_ptr<StdoutLogAppender> ptr;

    static StdoutLogAppender::ptr getInstance();
    void log(Logger::ptr logger,LogLevel::Level level,LogEvent::ptr event)override;

private:
    StdoutLogAppender();
    StdoutLogAppender(const StdoutLogAppender& other)=delete;
    StdoutLogAppender& operator=(const StdoutLogAppender& other)=delete;
    StdoutLogAppender(StdoutLogAppender&& other)=delete;
    StdoutLogAppender& operator=(StdoutLogAppender&& other)=delete;

    static ptr m_self;
};
StdoutLogAppender::ptr StdoutLogAppender::m_self=StdoutLogAppender::getInstance();

//输出到日志文件
class FileLogAppender:public LogAppender{
private:
    FileLogAppender(const std::string& filename);

    std::string m_filename;
    std::ofstream m_ofilestream;

public:
    typedef std::shared_ptr<FileLogAppender> ptr;

    FileLogAppender(const FileLogAppender& other)=delete;
    FileLogAppender& operator=(const FileLogAppender& other)=delete;
    FileLogAppender(FileLogAppender&& other)=delete;
    FileLogAppender& operator=(FileLogAppender&& other)=delete;

    static FileLogAppender::ptr getInstance();
    void log(Logger::ptr logger,LogLevel::Level level,LogEvent::ptr event)override;

private:
    static ptr m_self;
};
FileLogAppender::ptr FileLogAppender::m_self=FileLogAppender::getInstance();

//=================== FormatItem 子类 ==============================
class MessageFormatItem:public Formatter::FormatItem{
public:
    MessageFormatItem(const std::string& str){}
    void format(std::ostream& os,std::shared_ptr<Logger> logger,LogLevel::Level level,LogEvent::ptr event)override;
};

class LevelFormatItem:public Formatter::FormatItem{
public:
    LevelFormatItem(const std::string& str){}
    void format(std::ostream& os,std::shared_ptr<Logger> logger,LogLevel::Level level,LogEvent::ptr event)override;
};

class ElapseFormatItem:public Formatter::FormatItem{
public:
    ElapseFormatItem(const std::string& str){}
    void format(std::ostream& os,std::shared_ptr<Logger> logger,LogLevel::Level level,LogEvent::ptr event)override;
};

class NameFormatItem:public Formatter::FormatItem{
public:
    NameFormatItem(const std::string& str){}
    void format(std::ostream& os,std::shared_ptr<Logger> logger,LogLevel::Level level,LogEvent::ptr event)override;
};

class ThreadFormatItem:public Formatter::FormatItem{
public:
    ThreadFormatItem(const std::string& str){}
    void format(std::ostream& os,std::shared_ptr<Logger> logger,LogLevel::Level level,LogEvent::ptr event)override;
};

class FiberFormatItem:public Formatter::FormatItem{
public:
    FiberFormatItem(const std::string& str){}
    void format(std::ostream& os,std::shared_ptr<Logger> logger,LogLevel::Level level,LogEvent::ptr event)override;
};

class DateTimeFormatItem:public Formatter::FormatItem{
private:
    std::string m_fmt;

public:
    DateTimeFormatItem(const std::string& date);

    void format(std::ostream& os,std::shared_ptr<Logger> logger,LogLevel::Level level,LogEvent::ptr event)override;
};

class FileFormatItem:public Formatter::FormatItem{
public:
    FileFormatItem(const std::string& str){}
    void format(std::ostream& os,std::shared_ptr<Logger> logger,LogLevel::Level level,LogEvent::ptr event)override;
};

class LineFormatItem:public Formatter::FormatItem{
public:
    LineFormatItem(const std::string& str){}
    void format(std::ostream& os,std::shared_ptr<Logger> logger,LogLevel::Level level,LogEvent::ptr event)override;
};

class NewLineFormatItem:public Formatter::FormatItem{
public:
    NewLineFormatItem(const std::string& str){}
    void format(std::ostream& os,std::shared_ptr<Logger> logger,LogLevel::Level level,LogEvent::ptr event)override;
};

class TabFormatItem:public Formatter::FormatItem{
public:
    TabFormatItem(const std::string& str){}
    void format(std::ostream& os,std::shared_ptr<Logger> logger,LogLevel::Level level,LogEvent::ptr event)override;
};

class StringFormatItem:public Formatter::FormatItem{
private:
    std::string m_string;

public:
    StringFormatItem(const std::string& str);

    void format(std::ostream& os,std::shared_ptr<Logger> logger,LogLevel::Level level,LogEvent::ptr event)override;
};