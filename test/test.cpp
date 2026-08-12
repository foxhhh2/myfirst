#include <iostream>
#include <thread>
#include <pthread.h>
#include "log.h"

int main(){
    Logger::ptr log=std::make_shared<Logger>();
    log->AddAppender(StdoutLogAppender::getInstance());

    LogEvent::ptr event=std::make_shared<LogEvent>(__FILE__,LogLevel::Level::DEBUG,__LINE__,0,pthread_self(),78,time(0),log->getName(),"yyxnb");
    log->log(event);

    return 0;
}