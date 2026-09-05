#include <iostream>
#include "server/appender.h"

namespace fox{

//================= stdout ======================
StdoutAppender::StdoutAppender(int):LogAppender(1){}
StdoutAppender::StdoutAppender(LogLevel level):LogAppender(),m_level(level){}
StdoutAppender::StdoutAppender(int,LogLevel level):LogAppender(1),m_level(level){}

StdoutAppender::StdoutAppender(const std::string& pattern):LogAppender(pattern){}
StdoutAppender::StdoutAppender(int,const std::string& pattern):LogAppender(1,pattern){}

StdoutAppender::StdoutAppender(LogLevel level,const std::string& pattern):LogAppender(pattern),m_level(level){}
StdoutAppender::StdoutAppender(int,LogLevel level,const std::string& pattern):LogAppender(1,pattern),m_level(level){}

void StdoutAppender::logline(const std::string& line){
    std::lock_guard<std::mutex> lock(mtx);
    fprintf(stdout,"%s",line.c_str());
}

void StdoutAppender::flush(){
    std::lock_guard<std::mutex> lock(mtx);
    fflush(stdout);
}

//================== file ===========================
FileAppender::FileAppender(int):LogAppender(1){reopen();}
FileAppender::FileAppender(LogLevel level):LogAppender(),m_level(level){reopen();}
FileAppender::FileAppender(int,LogLevel level):LogAppender(1),m_level(level){reopen();}

FileAppender::FileAppender(LogLevel level,const std::string& file):LogAppender(),m_level(level),m_file(file){reopen();}
FileAppender::FileAppender(int,LogLevel level,const std::string& file):LogAppender(1),m_level(level),m_file(file){reopen();}

FileAppender::FileAppender(LogLevel level,const std::string& file,const std::string& pattern):LogAppender(pattern),m_level(level),m_file(file){reopen();}
FileAppender::FileAppender(int,LogLevel level,const std::string& file,const std::string& pattern):LogAppender(1,pattern),m_level(level),m_file(file){reopen();}

FileAppender::FileAppender(const std::string& pattern):LogAppender(pattern){reopen();}
FileAppender::FileAppender(int,const std::string& pattern):LogAppender(1,pattern){reopen();}

FileAppender::~FileAppender(){
    m_of.flush();
    m_of.close();
}

void FileAppender::logline(const std::string& line){
    std::lock_guard<std::mutex> lock(mtx);
    m_of<<line;
    if(auto_flush){
        m_of.flush();
    }
}

void FileAppender::flush(){
    std::lock_guard<std::mutex> lock(mtx);
    m_of.flush();
}

void FileAppender::autoflush(){
    std::lock_guard<std::mutex> lock(mtx);
    auto_flush=true;
}

void FileAppender::closeAuto(){
    std::lock_guard<std::mutex> lock(mtx);
    auto_flush=false;
}

bool FileAppender::reopen(){
    std::lock_guard<std::mutex> lock(mtx);
    if(m_of.is_open()){
        m_of.flush();
        m_of.close();
    }
    m_of.open(m_file,std::ios::app|std::ios::out);
    if(!m_of.is_open()){
        std::cerr<<"[log] FileAppender: open "<<m_file<<" failed\n";
        m_isError=true;
    }
    return !m_isError;
}

bool FileAppender::error(){
    std::lock_guard<std::mutex> lock(mtx);
    return m_isError;
}

bool FileAppender::setFile(const std::string& file){
    std::string save_f;
    {
        std::lock_guard<std::mutex> lock(mtx);
        save_f=std::move(m_file);
        m_file=file;
    }
    if(!reopen()){
        std::lock_guard<std::mutex> lock(mtx);
        m_file=std::move(save_f);
        return false;
    }
    return true;
}
    
} // namespace fox
