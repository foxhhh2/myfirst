#pragma once

#include <iostream>
#include <vector>
#include "server/logevent.h"

namespace fox{

#define DEFALUT_PATTERN "%d{%Y-%m-%d %H:%M:%S}%T%t%T%F%T[%p]%T[%c]%T%f:%l%T%m%n"

class Formatter{
private:
    struct Item{
        enum Kind{
            CONTENT,
            DATE,
            LEVEL,
            THREAD,
            LOGGER,
            TEXT,
            FILE,
            LINE,
            NEWLINE,
            ELAPSE,
            TAB,
            FIBER
        }kind;
        std::string msg;
    };

    std::string m_pattern=DEFALUT_PATTERN;
    std::vector<Item> m_items;
    bool m_isError=true;

    void appendDate(Item& item,const LogEvent& event,std::ostream& out);

public:
    Formatter(const std::string& pattern):m_pattern(pattern){parse();}
    Formatter(const std::string& pattern,int):m_pattern(pattern){}
    Formatter(){parse();}
    Formatter(int){}
    
    const std::string& getPattern()const{return m_pattern;}
    void setPattern(const std::string& pattern){
        m_pattern=pattern;
        parse();
        if(m_isError){
            std::cerr<<"Formatter's pattern is error in "<<m_pattern<<std::endl;
        }
    }
    std::string format(const LogEvent& event);
    const bool error()const{return m_isError;}
    void parse();
};

} // namespace fox
