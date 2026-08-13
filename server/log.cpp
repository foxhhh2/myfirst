#include <iostream>
#include <sstream>
#include <functional>
#include <tuple>
#include "log.h"

// ========== Logger =============================
Logger::Logger(LogLevel::Level level,const std::string& name):m_name(name),m_level(level){
    m_defaultFormatter=std::make_shared<Formatter>("%d{%Y-%m-%d %H:%M:%S}%T%t%T%F%T[%p]%T[%c]%T%f:%l%T%m%n");
}

Logger::Logger(const std::string& fmt,LogLevel::Level level,const std::string& name):m_name(name),m_level(level){
    m_defaultFormatter=std::make_shared<Formatter>(fmt);
}

Logger::Logger(const Formatter::ptr& fmt,LogLevel::Level level,const std::string& name):m_name(name),m_level(level){
    m_defaultFormatter=fmt;
}

Logger::Logger(Formatter::ptr&& fmt,LogLevel::Level level,const std::string& name):m_name(name),m_level(level),m_defaultFormatter(std::move(fmt)){}

void Logger::log(LogEvent::ptr event){
    if(event->getLevel()>=m_level){
        for(auto& i:m_appenders){
            i->log(event);
        }
    }
}

void Logger::AddAppender(LogAppender::ptr appender){
    if(appender->getFormatter()==nullptr){
        appender->setFormatter(m_defaultFormatter);
    }
    m_appenders.push_back(appender);
}

void Logger::DelAppender(LogAppender::ptr appender){
    m_appenders.remove(appender);
}

LogLevel::Level Logger::getLevel()const{
    return m_level;
}

void Logger::setLevel(LogLevel::Level level){
    m_level=level;
}

const std::string& Logger::getName()const{
    return m_name;
}

Logger& Logger::operator<<(const std::string& str){
    LOG_FMT_DEBUG(this,"%s",str.data());
    return *this;
}

// =============== LogAppender ===========================
LogAppender::LogAppender(LogLevel::Level level,Formatter::ptr formatter):m_level(level),m_formatter(formatter){}

void LogAppender::setFormatter(Formatter::ptr formatter){
    m_formatter=formatter;
}

Formatter::ptr LogAppender::getFormatter()const{
    return m_formatter;
}

void LogAppender::setLevel(LogLevel::Level level){
    m_level=level;
}

LogLevel::Level LogAppender::getLevel()const{
    return m_level;
}

FileLogAppender::FileLogAppender(LogLevel::Level level,const std::string& filename):m_filename(filename),m_haserror(false),LogAppender(level){
    if(!m_filename.empty()){
        m_ofilestream.open(m_filename,std::ios::app|std::ios::out);
        if(!m_ofilestream.is_open()){
            m_haserror=true;
            std::cerr<<"[LOG ERROR] FileLogAppender: failed to open file: "<<m_filename<<std::endl;
        }
    }
}

bool FileLogAppender::setFile(const std::string& filename){
    if(m_ofilestream.is_open()){
        m_ofilestream.flush();
        m_ofilestream.close();
    }
    m_filename=filename;
    m_ofilestream.open(m_filename,std::ios::app|std::ios::out);
    if(!m_ofilestream.is_open()){
        m_haserror=true;
        std::cerr<<"[LOG ERROR] FileLogAppender: failed to open file: "<<m_filename<<std::endl;
        return false;
    }
    m_haserror=false;
    return true;
}

bool FileLogAppender::reopen(){
    if(m_filename.empty()){
        return false;
    }
    return setFile(m_filename);
}

void FileLogAppender::log(LogEvent::ptr event){
    if(!m_ofilestream.is_open()||m_haserror){
        if(!reopen()){
            std::lock_guard<std::mutex> lock(mtx);
            std::cerr<<m_formatter->format(event);
            return;
        }
    }
    if(event->getLevel()>=m_level){
        std::lock_guard<std::mutex> lock(mtx);
        m_ofilestream<<m_formatter->format(event);
        m_ofilestream.flush();
    }
}

StdoutLogAppender::StdoutLogAppender(LogLevel::Level level):LogAppender(level){}

StdoutLogAppender::ptr StdoutLogAppender::getInstance(){
    static std::shared_ptr<StdoutLogAppender> m_self(new StdoutLogAppender());
    return m_self;
}

void StdoutLogAppender::log(LogEvent::ptr event){
    std::lock_guard<std::mutex> lock(mtx);
    if(event->getLevel()>=m_level){
        std::cout<<m_formatter->format(event);
    }
}

//=================== LogLevel ===========================
const char* LogLevel::ToString(Level level){
    switch(level){
    case Level::DEBUG:
        return "DEBUG";

    case Level::INFO:
        return "INFO";

    case Level::WARN:
        return "WARN";

    case Level::ERROR:
        return "ERROR";

    case Level::FATAL:
        return "FATAL";
    }
    return "";
}


//=============== Formatter ==============================
Formatter::Formatter(const std::string& pattern):m_pattern(pattern){
    init();
}

//log4j 格式
/*
%m‌：日志消息内容（代码中传入的字符串）
‌%p‌ 或 ‌%level‌：日志级别（DEBUG/INFO/WARN/ERROR/FATAL）
‌%d{格式}‌：时间戳，默认 ISO8601，可自定义如 yyyy-MM-dd HH:mm:ss,SSS
‌%t‌：产生日志的线程名
‌%c‌：Logger 名称（通常为全限定类名），%c{1} 仅输出最后一段类名
‌%M‌：方法名；‌ 
%L‌：代码行号；‌
%F‌：源文件名；‌
%l‌：位置简写（类。方法 (文件：行)）
‌%n‌：平台无关换行符；‌
%r‌：应用启动至今毫秒数；‌
%x/%X{key}‌：NDC/MDC 上下文信息
支持宽度修饰：%-5p（左对齐占 5 位）、%20c（右对齐补空格）、%.30c（超 30 截断）‌‌
*/

std::string Formatter::format(LogEvent::ptr event){
    std::stringstream ss;
    for(auto& i:m_items){
        i->format(ss,event);
    }
    return ss.str();
}

void Formatter::init(){
    //str,format,type
    std::vector<std::tuple<std::string,std::string,int>> vec;
    std::string str;
    int n=m_pattern.size();
    for(size_t i=0;i<n;i++){
        if(m_pattern[i]!='%'){
            str+=m_pattern[i];
        }
        else{
            size_t pos=i+1;
            int fmt_status=0;
            size_t fmt_begin=0;

            std::string elstr;
            std::string fmt;
            while(pos<n){
                if(fmt_status!=1&&(!isalnum(m_pattern[pos])&&(!(m_pattern[pos]=='{'||m_pattern[pos]=='}')))){
                    break;
                }
                if(fmt_status==0){
                    if(m_pattern[pos]=='{'){
                        elstr=m_pattern.substr(i+1,pos-i-1);
                        fmt_status=1;
                        fmt_begin=pos;
                        continue;
                    }
                }
                if(fmt_status==1){
                    if(m_pattern[pos]=='}'){
                        fmt=m_pattern.substr(fmt_begin+1,pos-fmt_begin-1);
                        fmt_status=2;
                        continue;
                    }
                }
                pos++;
            }
            if(!str.empty()){
                vec.emplace_back(str,"",0);
                str.clear();
            }
            if(fmt_status==0){
                elstr=m_pattern.substr(i+1,pos-i-1);
                vec.emplace_back(elstr,fmt,1);
            }
            else if(fmt_status==1){
                std::cout<<"pattern parse error: "<<m_pattern<<" - "<<m_pattern.substr(i)<<std::endl;
                vec.emplace_back("<<pattern error>>",fmt,0);
            }
            else if(fmt_status==2){
                vec.emplace_back(elstr,fmt,1);
            }
            i=pos-1;
        }
    }
    if(!str.empty()){
        vec.emplace_back(str,"",0);
        str.clear();
    }
    static std::map<std::string,std::function<FormatItem::ptr(const std::string& str)>> s_format_items={
        {"m",FormatItem::createItem<MessageFormatItem>},
        {"p",FormatItem::createItem<LevelFormatItem>},
        {"r",FormatItem::createItem<ElapseFormatItem>},
        {"c",FormatItem::createItem<NameFormatItem>},
        {"t",FormatItem::createItem<ThreadFormatItem>},
        {"n",FormatItem::createItem<NewLineFormatItem>},
        {"d",FormatItem::createItem<DateTimeFormatItem>},
        {"f",FormatItem::createItem<FileFormatItem>},
        {"l",FormatItem::createItem<LineFormatItem>},
        {"F",FormatItem::createItem<FiberFormatItem>},
        {"T",FormatItem::createItem<TabFormatItem>}
    };

    for(auto& i:vec){
        auto [first,second,third]=i;
        if(third==0){
            m_items.push_back(std::make_shared<StringFormatItem>(first));
        }
        else{
            auto it=s_format_items.find(first);
            if(it!=s_format_items.end()){
                m_items.push_back(it->second(second));
            }
            else{
                m_items.push_back(std::make_shared<StringFormatItem>("<<error format: %"+first+">>"));
            }
        }
        //std::cout<<first<<" - "<<second<<" - "<<third<<std::endl;
    }
}

void MessageFormatItem::format(std::ostream& os,LogEvent::ptr event){
    os<<event->getContent();
}

void LevelFormatItem::format(std::ostream& os,LogEvent::ptr event){
    os<<LogLevel::ToString(event->getLevel());
}

void ElapseFormatItem::format(std::ostream& os,LogEvent::ptr event){
    os<<event->getElapse();
}

void NameFormatItem::format(std::ostream& os,LogEvent::ptr event){
    os<<event->getLoggerName();
}

void ThreadFormatItem::format(std::ostream& os,LogEvent::ptr event){
    os<<event->getThreadid();
}

void FiberFormatItem::format(std::ostream& os,LogEvent::ptr event){
    os<<event->getFiberid();
}

DateTimeFormatItem::DateTimeFormatItem(const std::string& fmt):m_fmt(fmt){
    if(m_fmt.empty()){
        m_fmt="%Y-%m-%d %H:%M:%S";
    }
}

void DateTimeFormatItem::format(std::ostream& os,LogEvent::ptr event){
    tm t;
    time_t ti=event->getTime();
    localtime_r(&ti,&t);
    char buf[64]={0};
    strftime(buf,64,m_fmt.data(),&t);
    os<<buf;
}

void FileFormatItem::format(std::ostream& os,LogEvent::ptr event){
    os<<event->getFile();
}

void LineFormatItem::format(std::ostream& os,LogEvent::ptr event){
    os<<event->getLine();
}

void NewLineFormatItem::format(std::ostream& os,LogEvent::ptr event){
    os<<std::endl;
}

void TabFormatItem::format(std::ostream& os,LogEvent::ptr event){
    os<<"\t";
}

StringFormatItem::StringFormatItem(const std::string& str):m_string(str){}

void StringFormatItem::format(std::ostream& os,LogEvent::ptr event){
    os<<m_string;
}

//============== LogEvent =======================
LogEvent::LogEvent(const char* file,LogLevel::Level level,int32_t line,uint32_t elapse,uint32_t threadid,uint64_t fiberid,uint64_t time,std::string loggername,const std::string& content)
    :m_file(file),m_level(level),m_line(line),m_elapse(elapse),m_threadid(threadid),m_fiberid(fiberid),m_time(time),m_loggername(loggername),m_content(content){

}

LogEvent::LogEvent(const char* file,LogLevel::Level level,int32_t line,uint32_t elapse,uint32_t threadid,uint64_t fiberid,uint64_t time,std::string loggername)
    :m_file(file),m_level(level),m_line(line),m_elapse(elapse),m_threadid(threadid),m_fiberid(fiberid),m_time(time),m_loggername(loggername){

}

const char* LogEvent::getFile()const{
    return m_file;
}

int32_t LogEvent::getLine()const{
    return m_line;
}

uint32_t LogEvent::getElapse()const{
    return m_elapse;
}
LogLevel::Level LogEvent::getLevel()const{
    return m_level;
}
uint32_t LogEvent::getThreadid()const{
    return m_threadid;
}

uint32_t LogEvent::getFiberid()const{
    return m_fiberid;
}

uint64_t LogEvent::getTime()const{
    return m_time;
}

std::string LogEvent::getContent()const{
    return m_content.str();
}

const std::string& LogEvent::getLoggerName()const{
    return m_loggername;
}

std::stringstream& LogEvent::SS(){
    return m_content;
}

void LogEvent::format(const char* fmt,...){
    va_list al;
    va_start(al,fmt);
    char* str=nullptr;
    int len=vasprintf(&str,fmt,al);
    va_end(al);
    if(len>=0){
        m_content.str(str);
        free(str);
    }
}

//======================== LogEventWrap ===============================
LogEventWrap::LogEventWrap(LogEvent::ptr event,std::shared_ptr<Logger> logger):m_event(event),m_logger(logger){}

LogEventWrap::~LogEventWrap(){
    m_logger->log(m_event);
}

//=================== Log ====================================
Log::Log(){
    m_root=std::make_shared<Logger>();
    m_root->AddAppender(StdoutLogAppender::getInstance());
}

Logger::ptr Log::getLogger(const std::string& name,int){
    auto it=m_loggers.find(name);
    if(it==m_loggers.end()){
        return m_root;
    }
    return it->second;
}

Logger& Log::getLogger(const std::string& name){
    auto it=m_loggers.find(name);
    if(it==m_loggers.end()){
        return *m_root;
    }
    return *(it->second);
}

Logger::ptr Log::getRoot(int){
    return m_root;
}

Logger& Log::getRoot(){
    return *m_root;
}

void Log::init(){

}

Log* Log::getInstance(){
    static Log log;
    return &log;
}