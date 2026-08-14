#include <iostream>
#include <vector>
#include <thread>
#include <pthread.h>
#include <chrono>
#include <memory>
#include "log.h"

#define N 10
#define SIN 100000

void runstdout(){
    for(int i=0;i<SIN;i++){
        //LOG_FMT_INFO(LOGGER_ROOT,"yyx");
        LOG_INFO(LOGGER_ROOT)<<"yyx"<<2778;
    }
}

void runfile(){
    for(int i=0;i<SIN;i++){
        //LOG_FMT_INFO(LOGGER_ROOT,"yyx");
        LOG_INFO(LOGGER_ROOT)<<"yyx"<<2778;
    }
}

void singal(){
    //1406 stdout
    std::chrono::steady_clock::time_point start=std::chrono::steady_clock::now();
    runfile();
    std::chrono::steady_clock::time_point end=std::chrono::steady_clock::now();
    auto cost=end-start;
    auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(cost);
    std::cout<<ms.count()<<std::endl;
}

void multi(){
    //16107 stdout
    std::vector<std::thread> ths;
    std::chrono::steady_clock::time_point start=std::chrono::steady_clock::now();
    for(int i=0;i<N;i++){
        ths.emplace_back(runfile);
    }

    for(auto& i:ths){
        i.join();
    }
    std::chrono::steady_clock::time_point end=std::chrono::steady_clock::now();
    auto cost=end-start;
    auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(cost);
    std::cout<<ms.count()<<std::endl;
}

int main(){
    auto lg=LOGGER_ROOT;
    lg->clear();
    lg->addAppender(std::make_shared<server::FileAppender>("./test.log"));
    singal();

    return 0;
}