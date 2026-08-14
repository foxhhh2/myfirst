#pragma once

#include <vector>
#include "logevent.h"

namespace server{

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

    std::string m_pattern;
    std::vector<Item> m_items;

    void parse();
    void appendDate(Item& item,const LogEvent& event,std::ostream& out);

public:
    Formatter(const std::string& pattern="%d{%Y-%m-%d %H:%M:%S}%T%t%T%F%T[%p]%T[%c]%T%f:%l%T%m%n");
    
    const std::string& pattern(){return m_pattern;}
    std::string format(const LogEvent& event);
};

} // namespace server
