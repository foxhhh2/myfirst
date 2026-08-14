#include <iostream>
#include "appender.h"

namespace server{

//================= stdout ======================
StdoutAppender::StdoutAppender(LogLevel level):LogAppender(){
    m_level=level;
}

void StdoutAppender::logline(const std::string& line){
    std::lock_guard<std::mutex> lock(mtx);
    std::cout<<line;
}

void StdoutAppender::flush(){
    std::lock_guard<std::mutex> lock(mtx);
    std::cout.flush();
}

//================== file ===========================
FileAppender::FileAppender(std::string file,LogLevel level):LogAppender(),m_file(std::move(file)){
    m_level=level;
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
    
} // namespace server
