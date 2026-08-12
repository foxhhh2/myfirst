#include <iostream>
#include <vector>
#include <thread>
#include <pthread.h>
#include "log.h"

#define N 13

void stdouttest(){
    Logger::ptr log=std::make_shared<Logger>();
    log->AddAppender(StdoutLogAppender::getInstance());
    LogEvent::ptr event=std::make_shared<LogEvent>(__FILE__,LogLevel::Level::DEBUG,__LINE__,0,pthread_self(),78,time(0),log->getName(),"yyxnb");
    log->log(event);
}

void filetest(){
    Logger::ptr log=std::make_shared<Logger>();
    log->AddAppender(std::make_shared<FileLogAppender>());
    LogEvent::ptr event=std::make_shared<LogEvent>(__FILE__,LogLevel::Level::WARN,__LINE__,0,pthread_self(),78,time(0),log->getName(),"yyxnb");
    log->log(event);
}

int main(){
    std::vector<std::thread> ths;
    for(int i=0;i<N;i++){
        ths.emplace_back(stdouttest);
    }
    for(auto& th:ths){
        th.detach();
    }

    filetest();

    return 0;
}