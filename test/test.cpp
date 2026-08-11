#include <iostream>
#include <thread>
#include <pthread.h>
#include "log.h"

int main(){
    Logger::ptr log=std::make_shared<Logger>();
    log->AddAppender(StdoutLogAppender::getInstance());

    LogEvent::ptr event=std::make_shared<LogEvent>(__FILE__,__LINE__,0,pthread_self(),78,time(0),"yyxnb");
    log->debug(event);

    return 0;
}