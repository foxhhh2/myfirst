#include <iostream>
#include <vector>
#include <thread>
#include <pthread.h>
#include "log.h"

#define N 13

void stdouttest(){
    Logger::ptr log=std::make_shared<Logger>();
    log->AddAppender(StdoutLogAppender::getInstance());
    LOG_FMT_DEBUG(log,"yyxnb");
}

void filetest(){
    Logger::ptr log=std::make_shared<Logger>();
    log->AddAppender(std::make_shared<FileLogAppender>());
    LOG_FMT_WARN(log,"yyxnb");
}

int main(){
    // std::vector<std::thread> ths;
    // for(int i=0;i<N;i++){
    //     ths.emplace_back(stdouttest);
    // }
    // for(auto& th:ths){
    //     th.detach();
    // }

    // filetest();

    // Log* log=Log::getInstance();
    // auto logger=log->getRoot();
    // logger<<"yyxnb"<<"nb";

    LOG_ERROR(LOG_ROOT)<<"yyxnb"<<"yk";

    return 0;
}