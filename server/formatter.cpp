#include <iostream>
#include <sstream>
#include <unordered_map>
#include <tuple>
#include<ctime>
#include "server/formatter.h"

namespace fox{

void Formatter::appendDate(Item& item,const LogEvent& event,std::ostream& out){
    if(item.msg.empty()){
        item.msg="%Y-%m-%d %H:%M:%S";
    }
    time_t ti=std::chrono::system_clock::to_time_t(event.m_time);
    tm t;
    localtime_r(&ti,&t);
    char buf[64];
    strftime(buf,64,item.msg.c_str(),&t);
    out<<buf;
}

std::string Formatter::format(const LogEvent& event){
    std::ostringstream out;

    for (Item& item : m_items) {
        switch (item.kind) {
        case Item::TEXT:
            out<<item.msg;
            break;
        case Item::DATE:
            appendDate(item,event,out);
            break;
        case Item::LEVEL:
            out<<ToString(event.m_level);
            break;
        case Item::THREAD:
            out<<event.m_threadid;
            break;
        case Item::LOGGER:
            out<<event.m_log_name ? event.m_log_name:"";
            break;
        case Item::CONTENT:
            out<<event.m_content;
            break;
        case Item::FILE:
            out<<event.m_file ? event.m_file : "";
            break;
        case Item::LINE:
            out<<event.m_line;
            break;
        case Item::NEWLINE:
            out<<"\n";
            break;
        case Item::TAB:
            out<<"\t";
            break;
        case Item::FIBER:
            out<<event.m_fiberid;
            break;
        }
    }
    return out.str();
}

void Formatter::parse(){
    m_items.clear();
    bool iserror=false;
    //str,format,type
    std::vector<std::tuple<std::string,std::string,int>> vec;
    std::string str;
    int n=m_pattern.size();
    for(size_t i=0;i<n;i++){
        if(m_pattern[i]!='%'){
            str+=m_pattern[i];
        }
        else{
            size_t pos=i+1;
            int fmt_status=0;
            size_t fmt_begin=0;

            std::string elstr;
            std::string fmt;
            while(pos<n){
                if(fmt_status!=1&&(!isalnum(m_pattern[pos])&&(!(m_pattern[pos]=='{'||m_pattern[pos]=='}')))){
                    break;
                }
                if(fmt_status==0){
                    if(m_pattern[pos]=='{'){
                        elstr=m_pattern.substr(i+1,pos-i-1);
                        fmt_status=1;
                        fmt_begin=pos;
                        continue;
                    }
                }
                if(fmt_status==1){
                    if(m_pattern[pos]=='}'){
                        fmt=m_pattern.substr(fmt_begin+1,pos-fmt_begin-1);
                        fmt_status=2;
                        continue;
                    }
                }
                pos++;
            }
            if(!str.empty()){
                vec.emplace_back(str,"",0);
                str.clear();
            }
            if(fmt_status==0){
                elstr=m_pattern.substr(i+1,pos-i-1);
                vec.emplace_back(elstr,fmt,1);
            }
            else if(fmt_status==1){
                std::cout<<"pattern parse error: "<<m_pattern<<" - "<<m_pattern.substr(i)<<std::endl;
                vec.emplace_back("<<pattern error>>",fmt,0);
                iserror=true;
            }
            else if(fmt_status==2){
                vec.emplace_back(elstr,fmt,1);
            }
            i=pos-1;
        }
    }
    if(!str.empty()){
        vec.emplace_back(str,"",0);
        str.clear();
    }
    
    static std::unordered_map<std::string,Item::Kind> s_format_items{
        {"m",Item::CONTENT},
        {"p",Item::LEVEL},
        {"r",Item::ELAPSE},
        {"c",Item::LOGGER},
        {"t",Item::THREAD},
        {"n",Item::NEWLINE},
        {"d",Item::DATE},
        {"f",Item::FILE},
        {"l",Item::LINE},
        {"F",Item::FIBER},
        {"T",Item::TAB}
    };
    for(auto& i:vec){
        auto [first,second,third]=i;
        Item item;
        if(third==0){
            item.kind=Item::TEXT;
            item.msg=first;
            m_items.push_back(item);
        }
        else{
            auto it=s_format_items.find(first);
            if(it!=s_format_items.end()){
                item.kind=it->second;
                item.msg=second;
                m_items.push_back(item);
            }
            else{
                item.kind=Item::TEXT;
                item.msg="<<error format: %"+first+">>";
                m_items.push_back(item);
                iserror=true;
            }
        }
        //std::cout<<first<<" - "<<second<<" - "<<third<<std::endl;
    }
    m_isError=iserror;
}

} // namespace fox
