#include <iostream>
#include "appender.h"

namespace server{

//================= stdout ======================
StdoutAppender::StdoutAppender(LogLevel level):LogAppender(level){}

void StdoutAppender::logline(const std::string& line){
    std::lock_guard<std::mutex> lock(mtx);
    fprintf(stdout,"%s",line.c_str());
}

void StdoutAppender::flush(){
    std::lock_guard<std::mutex> lock(mtx);
    fflush(stdout);
}

//================== file ===========================
FileAppender::FileAppender(LogLevel level,std::string file):LogAppender(level),m_file(std::move(file)){
    m_of.open(m_file,std::ios::app|std::ios::out);
    if(!m_of.is_open()){
        std::cerr<<"[log] FileAppender: open "<<m_file<<" failed\n";
    }
}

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
    auto_flush=true;
}

void FileAppender::closeAuto(){
    auto_flush=false;
}

bool FileAppender::reopen(){
    std::lock_guard<std::mutex> lock(mtx);
    if(m_of.is_open()){
        m_of.flush();
        m_of.close();
    }
    m_of.open(m_file,std::ios::app|std::ios::out);
    return m_of.is_open();
}
    
} // namespace server
