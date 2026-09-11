#include "server/http/http.h"

namespace fox{
namespace http{

//========================== HttpRequest =====================================
HttpRequest::HttpRequest(uint8_t v,bool keep_alive):m_method(HttpMethod::GET),m_version(v),m_is_keep_alive(keep_alive),m_path("/"){}

std::string HttpRequest::get_header(const std::string& key,const std::string& def)const{
    auto it=m_headers.find(key);
    if(it!=m_headers.end()){
        return it->second;
    }
    return def;
}

std::string HttpRequest::get_param(const std::string& key,const std::string& def)const{
    auto it=m_params.find(key);
    if(it!=m_params.end()){
        return it->second;
    }
    return def;
}

std::string HttpRequest::get_cookie(const std::string& key,const std::string& def)const{
    auto it=m_cookies.find(key);
    if(it!=m_cookies.end()){
        return it->second;
    }
    return def;
}

void HttpRequest::set_header(const std::string& key,const std::string& value){
    m_headers[key]=value;
}

void HttpRequest::set_param(const std::string& key,const std::string& value){
    m_params[key]=value;
}

void HttpRequest::set_cookie(const std::string& key,const std::string& value){
    m_cookies[key]=value;
}

void HttpRequest::del_header(const std::string& key){
    m_headers.erase(key);
}

void HttpRequest::del_param(const std::string& key){
    m_params.erase(key);
}

void HttpRequest::del_cookie(const std::string& key){
    m_cookies.erase(key);
}

bool HttpRequest::has_header(const std::string& key,std::string* value)const{
    auto it=m_headers.find(key);
    if(it!=m_headers.end()){
        if(value){
            *value=it->second;
        }
        return true;
    }
    return false;
}

bool HttpRequest::has_param(const std::string& key,std::string* value)const{
    auto it=m_params.find(key);
    if(it!=m_params.end()){
        if(value){
            *value=it->second;
        }
        return true;
    }
    return false;
}

bool HttpRequest::has_cookie(const std::string& key,std::string* value)const{
    auto it=m_cookies.find(key);
    if(it!=m_cookies.end()){
        if(value){
            *value=it->second;
        }
        return true;
    }
    return false;
}

HttpMethod StringToMethod(std::string_view meth){
#define XX(num,name,string)\
    if(meth==#name||meth==#num||meth==#string){\
        return HttpMethod::name;\
    }
    HTTP_METHOD_MAP(XX)
#undef XX
    return HttpMethod::UNKNOW;
}

const char* MethodToChars(const HttpMethod meth){
    switch(meth){
#define XX(num,name,string)\
    case HttpMethod::name:\
        return #string;
    HTTP_METHOD_MAP(XX)
#undef XX
    default:
        return "unknow";
    }
}

std::string MethodToString(const HttpMethod meth){
    switch(meth){
#define XX(num,name,string)\
    case HttpMethod::name:\
        return #string;
    HTTP_METHOD_MAP(XX)
#undef XX
    default:
        return "unknow";
    }
}

HttpStatus StringToStatus(std::string_view sta){
#define XX(num,name,string)\
    if(sta==#name||sta==#num||sta==#string){\
        return HttpStatus::name;\
    }
    HTTP_STATUS_MAP(XX)
#undef XX
    return HttpStatus::UNKNOW;
}

const char* StatusToChars(const HttpStatus sta){
    switch(sta){
#define XX(num,name,string)\
    case HttpStatus::name:\
        return #string;
    HTTP_STATUS_MAP(XX)
#undef XX
    default:
        return "unknow";
    }
}

std::string StatusToString(const HttpStatus sta){
    switch(sta){
#define XX(num,name,string)\
    case HttpStatus::name:\
        return #string;
    HTTP_STATUS_MAP(XX)
#undef XX
    default:
        return "unknow";
    }
}

std::ostream& HttpRequest::dump(std::ostream& os)const{
    os<<MethodToChars(m_method)<<' '<<m_path
        <<(m_query.empty() ? "":"?")<<m_query
        <<(m_fragment.empty() ? "":"#")<<m_fragment
        <<" HTTP/"<<(m_version>>4)<<'.'<<(m_version&0x0f)<<"\r\n"
        <<"connection: "<<(m_is_keep_alive ? "keep-alive":"close")<<"\r\n";
    for(auto& i:m_headers){
        if(strcasecmp(i.first.c_str(),"connection")!=0){
            os<<i.first<<": "<<i.second<<"\r\n";
        }
    }
    if(m_body.empty()){
        os<<"\r\n";
    }
    else{
        os<<"content-length: "<<m_body.size()<<"\r\n\r\n"<<m_body;
    }
    return os;
}

std::ostream& operator<<(std::ostream& os,const HttpRequest& hr){
    return hr.dump(os);
}

std::string HttpRequest::MethodToString(){
    return fox::http::MethodToString(m_method);
}

//========================== HttpResponse =====================================
HttpResponse::HttpResponse(uint8_t v,bool keep_alive):m_status(HttpStatus::OK),m_version(v),m_is_keep_alive(keep_alive){}

std::string HttpResponse::get_header(const std::string& key,const std::string& def)const{
    auto it=m_headers.find(key);
    if(it!=m_headers.end()){
        return it->second;
    }
    return def;
}

void HttpResponse::set_header(const std::string& key,const std::string& value){
    m_headers[key]=value;
}

void HttpResponse::del_header(const std::string& key){
    m_headers.erase(key);
}

bool HttpResponse::has_header(const std::string& key,std::string* value)const{
    auto it=m_headers.find(key);
    if(it!=m_headers.end()){
        if(value){
            *value=it->second;
        }
        return true;
    }
    return false;
}

std::ostream& HttpResponse::dump(std::ostream& os)const{
    os<<"HTTP/"<<(m_version>>4)<<'.'<<(m_version&0x0f)
        <<' '<<(uint16_t)m_status
        <<' '<<(m_reason.empty() ? fox::http::StatusToChars(m_status):m_reason)<<"\r\n"
        <<"connection: "<<(m_is_keep_alive ? "keep-alive":"close")<<"\r\n";
    for(auto& i:m_headers){
        if(strcasecmp(i.first.c_str(),"connection")!=0){
            os<<i.first<<": "<<i.second<<"\r\n";
        }
    }
    if(m_body.empty()){
        os<<"\r\n";
    }
    else{
        os<<"content-length: "<<m_body.size()<<"\r\n\r\n"<<m_body;
    }
    return os;
}

std::ostream& operator<<(std::ostream& os,const HttpResponse& hr){
    return hr.dump(os);
}

std::string HttpResponse::StatusToString(){
    return fox::http::StatusToString(m_status);
}

} // namespace http
} // namespace fox
