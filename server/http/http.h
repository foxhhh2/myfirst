#pragma once

#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <cstring>
#include <algorithm>
#include <map>
#include <memory>
#include <stdint.h>
#include <vector>
#include <boost/lexical_cast.hpp>
#include <llhttp.h>


namespace fox{
namespace http{

/* Status Codes */
#undef HTTP_STATUS_MAP
#define HTTP_STATUS_MAP(XX)                                                   \
    XX(100, CONTINUE,                        Continue)                        \
    XX(101, SWITCHING_PROTOCOLS,             Switching Protocols)             \
    XX(102, PROCESSING,                      Processing)                      \
    XX(200, OK,                              OK)                              \
    XX(201, CREATED,                         Created)                         \
    XX(202, ACCEPTED,                        Accepted)                        \
    XX(203, NON_AUTHORITATIVE_INFORMATION,   Non-Authoritative Information)   \
    XX(204, NO_CONTENT,                      No Content)                      \
    XX(205, RESET_CONTENT,                   Reset Content)                   \
    XX(206, PARTIAL_CONTENT,                 Partial Content)                 \
    XX(207, MULTI_STATUS,                    Multi-Status)                    \
    XX(208, ALREADY_REPORTED,                Already Reported)                \
    XX(226, IM_USED,                         IM Used)                         \
    XX(300, MULTIPLE_CHOICES,                Multiple Choices)                \
    XX(301, MOVED_PERMANENTLY,               Moved Permanently)               \
    XX(302, FOUND,                           Found)                           \
    XX(303, SEE_OTHER,                       See Other)                       \
    XX(304, NOT_MODIFIED,                    Not Modified)                    \
    XX(305, USE_PROXY,                       Use Proxy)                       \
    XX(307, TEMPORARY_REDIRECT,              Temporary Redirect)              \
    XX(308, PERMANENT_REDIRECT,              Permanent Redirect)              \
    XX(400, BAD_REQUEST,                     Bad Request)                     \
    XX(401, UNAUTHORIZED,                    Unauthorized)                    \
    XX(402, PAYMENT_REQUIRED,                Payment Required)                \
    XX(403, FORBIDDEN,                       Forbidden)                       \
    XX(404, NOT_FOUND,                       Not Found)                       \
    XX(405, METHOD_NOT_ALLOWED,              Method Not Allowed)              \
    XX(406, NOT_ACCEPTABLE,                  Not Acceptable)                  \
    XX(407, PROXY_AUTHENTICATION_REQUIRED,   Proxy Authentication Required)   \
    XX(408, REQUEST_TIMEOUT,                 Request Timeout)                 \
    XX(409, CONFLICT,                        Conflict)                        \
    XX(410, GONE,                            Gone)                            \
    XX(411, LENGTH_REQUIRED,                 Length Required)                 \
    XX(412, PRECONDITION_FAILED,             Precondition Failed)             \
    XX(413, PAYLOAD_TOO_LARGE,               Payload Too Large)               \
    XX(414, URI_TOO_LONG,                    URI Too Long)                    \
    XX(415, UNSUPPORTED_MEDIA_TYPE,          Unsupported Media Type)          \
    XX(416, RANGE_NOT_SATISFIABLE,           Range Not Satisfiable)           \
    XX(417, EXPECTATION_FAILED,              Expectation Failed)              \
    XX(421, MISDIRECTED_REQUEST,             Misdirected Request)             \
    XX(422, UNPROCESSABLE_ENTITY,            Unprocessable Entity)            \
    XX(423, LOCKED,                          Locked)                          \
    XX(424, FAILED_DEPENDENCY,               Failed Dependency)               \
    XX(426, UPGRADE_REQUIRED,                Upgrade Required)                \
    XX(428, PRECONDITION_REQUIRED,           Precondition Required)           \
    XX(429, TOO_MANY_REQUESTS,               Too Many Requests)               \
    XX(431, REQUEST_HEADER_FIELDS_TOO_LARGE, Request Header Fields Too Large) \
    XX(451, UNAVAILABLE_FOR_LEGAL_REASONS,   Unavailable For Legal Reasons)   \
    XX(500, INTERNAL_SERVER_ERROR,           Internal Server Error)           \
    XX(501, NOT_IMPLEMENTED,                 Not Implemented)                 \
    XX(502, BAD_GATEWAY,                     Bad Gateway)                     \
    XX(503, SERVICE_UNAVAILABLE,             Service Unavailable)             \
    XX(504, GATEWAY_TIMEOUT,                 Gateway Timeout)                 \
    XX(505, HTTP_VERSION_NOT_SUPPORTED,      HTTP Version Not Supported)      \
    XX(506, VARIANT_ALSO_NEGOTIATES,         Variant Also Negotiates)         \
    XX(507, INSUFFICIENT_STORAGE,            Insufficient Storage)            \
    XX(508, LOOP_DETECTED,                   Loop Detected)                   \
    XX(510, NOT_EXTENDED,                    Not Extended)                    \
    XX(511, NETWORK_AUTHENTICATION_REQUIRED, Network Authentication Required) \

enum class HttpStatus:uint16_t{
#define XX(num, name, string) name = num,
    HTTP_STATUS_MAP(XX)
#undef XX
    UNKNOW=512
};


/* Request Methods */
#undef HTTP_METHOD_MAP
#define HTTP_METHOD_MAP(XX)           \
    XX(0,  DELETE,      DELETE)       \
    XX(1,  GET,         GET)          \
    XX(2,  HEAD,        HEAD)         \
    XX(3,  POST,        POST)         \
    XX(4,  PUT,         PUT)          \
    /* pathological */                \
    XX(5,  CONNECT,     CONNECT)      \
    XX(6,  OPTIONS,     OPTIONS)      \
    XX(7,  TRACE,       TRACE)        \
    /* WebDAV */                      \
    XX(8,  COPY,        COPY)         \
    XX(9,  LOCK,        LOCK)         \
    XX(10, MKCOL,       MKCOL)        \
    XX(11, MOVE,        MOVE)         \
    XX(12, PROPFIND,    PROPFIND)     \
    XX(13, PROPPATCH,   PROPPATCH)    \
    XX(14, SEARCH,      SEARCH)       \
    XX(15, UNLOCK,      UNLOCK)       \
    XX(16, BIND,        BIND)         \
    XX(17, REBIND,      REBIND)       \
    XX(18, UNBIND,      UNBIND)       \
    XX(19, ACL,         ACL)          \
    /* subversion */                  \
    XX(20, REPORT,      REPORT)       \
    XX(21, MKACTIVITY,  MKACTIVITY)   \
    XX(22, CHECKOUT,    CHECKOUT)     \
    XX(23, MERGE,       MERGE)        \
    /* upnp */                        \
    XX(24, MSEARCH,     M-SEARCH)     \
    XX(25, NOTIFY,      NOTIFY)       \
    XX(26, SUBSCRIBE,   SUBSCRIBE)    \
    XX(27, UNSUBSCRIBE, UNSUBSCRIBE)  \
    /* RFC-5789 */                    \
    XX(28, PATCH,       PATCH)        \
    XX(29, PURGE,       PURGE)        \
    /* CalDAV */                      \
    XX(30, MKCALENDAR,  MKCALENDAR)   \
    /* RFC-2068, section 19.6.1.2 */  \
    XX(31, LINK,        LINK)         \
    XX(32, UNLINK,      UNLINK)       \
    /* icecast */                     \
    XX(33, SOURCE,      SOURCE)       \

enum class HttpMethod:uint8_t{
#define XX(num, name, string) name = num,
    HTTP_METHOD_MAP(XX)
#undef XX
    UNKNOW=34
};

HttpMethod StringToMethod(std::string_view meth);
const char* MethodToChars(const HttpMethod meth);
std::string MethodToString(const HttpMethod meth);
HttpStatus StringToStatus(std::string_view sta);
const char* StatusToChars(const HttpStatus sta);
std::string StatusToString(const HttpStatus sta);

struct CaseInsensitiveLess{
    bool operator()(const std::string& lhs,const std::string& rhs)const{
        return strcasecmp(lhs.c_str(),rhs.c_str())<0;
    }
};

// 一条 Cookie。请求侧只用 name/value；响应侧(Set-Cookie)还会带上属性。
struct Cookie{
    std::string name;
    std::string value;
    std::string path;
    std::string domain;
    std::string expires;    // Expires 的原始字符串(含 "," 分隔符)，便于原样回写
    int64_t max_age=-1;     // Max-Age 秒数；-1 表示未设置
    bool secure=false;
    bool http_only=false;
    std::string same_site;  // "Strict"/"Lax"/"None"；空表示未设置

    // 序列化成 "name=value; Path=...; ..."(不含 "Set-Cookie: " 前缀)
    std::string dump()const;
};

//http version:
//  0x11:HTTP/1.1   0x10:HTTP/1.0
class HttpRequest{
public:
    using MapType=std::map<std::string,std::string,CaseInsensitiveLess>;
    HttpRequest(uint8_t v=0x11,bool keep_alive=true);

    //GET /url HTTP/1.1
    //Host: ...
    //
    //body
    std::ostream& dump(std::ostream& os)const;
    friend std::ostream& operator<<(std::ostream& os,const HttpRequest& hr);
    std::string MethodToString();

    HttpMethod method()const{return m_method;}
    uint8_t version()const{return m_version;}
    bool is_keep_alive()const{return m_is_keep_alive;}
    const std::string& path()const{return m_path;}
    const std::string& query()const{return m_query;}
    const std::string& fragment()const{return m_fragment;}
    const std::string& body()const{return m_body;}
    const MapType& headers()const{return m_headers;}
    const MapType& params()const{return m_params;}
    const MapType& cookie()const{return m_cookies;}
    void method(HttpMethod meth){m_method=meth;}
    void version(uint8_t _version){m_version=_version;}
    void set_keep_alive(bool keep_alive){m_is_keep_alive=keep_alive;}
    void path(std::string_view _path){m_path=_path;}
    void query(std::string_view _query){m_query=_query;}
    void fragment(std::string_view _fragment){m_fragment=_fragment;}
    void body(std::string_view _body){m_body=_body;}
    void headers(const MapType& _headers){m_headers=_headers;}
    void params(const MapType& _params){m_params=_params;}
    void cookie(const MapType& _cookie){m_cookies=_cookie;}

    std::string get_header(const std::string& key,const std::string& def="")const;
    std::string get_param(const std::string& key,const std::string& def="")const;
    std::string get_cookie(const std::string& key,const std::string& def="")const;
    void set_header(const std::string& key,const std::string& value);
    void set_param(const std::string& key,const std::string& value);
    void set_cookie(const std::string& key,const std::string& value);
    void del_header(const std::string& key);
    void del_param(const std::string& key);
    void del_cookie(const std::string& key);
    bool has_header(const std::string& key,std::string* value=nullptr)const;
    bool has_param(const std::string& key,std::string* value=nullptr)const;
    bool has_cookie(const std::string& key,std::string* value=nullptr)const;

    template<class T>
    bool header_as(const std::string& key,T& val){
        return get_as(m_headers,key,val);
    }
    template<class T>
    bool param_as(const std::string& key,T& val){
        return get_as(m_params,key,val);
    }
    template<class T>
    bool cookie_as(const std::string& key,T& val){
        return get_as(m_cookies,key,val);
    }

    template<class T>
    T get_header_as(const std::string& key,const T& def=T()){
        return ret_get_as(m_headers,key,def);
    }
    template<class T>
    T get_param_as(const std::string& key,const T& def=T()){
        return ret_get_as(m_params,key,def);
    }
    template<class T>
    T get_cookie_as(const std::string& key,const T& def=T()){
        return ret_get_as(m_cookies,key,def);
    }
private:
    template<class T>
    bool get_as(const MapType& m,const std::string& key,T& val){
        auto it=m.find(key);
        if(it==m.end()){
            return false;
        }
        try{
            val=boost::lexical_cast<T>(it->second);
            return true;
        }
        catch(...){}
        return false;
    }
    template<class T>
    T ret_get_as(const MapType& m,const std::string&  key,const T& def=T()){
        auto it=m.find(key);
        if(it==m.end()){
            return def;
        }
        try{
            return boost::lexical_cast<T>(it->second);
        }
        catch(...){}
        return def;
    }

    HttpMethod m_method;
    uint8_t m_version;
    bool m_is_keep_alive;

    std::string m_path;
    std::string m_query;
    std::string m_fragment;
    std::string m_body;

    MapType m_headers;
    MapType m_params;
    MapType m_cookies;
};
std::ostream& operator<<(std::ostream& os,const HttpRequest& hr);

class HttpResponse{
public:
    using MapType=std::map<std::string,std::string,CaseInsensitiveLess>;
    HttpResponse(uint8_t v=0x11,bool keep_alive=true);
    
    //HTTP/1.1 200 OK
    //connection: close
    //headers...
    //
    //...
    std::ostream& dump(std::ostream& os)const;
    friend std::ostream& operator<<(std::ostream& os,const HttpResponse& hr);
    std::string StatusToString();

    HttpStatus status()const{return m_status;}
    uint8_t version()const{return m_version;}
    bool is_keep_alive()const{return m_is_keep_alive;}
    const std::string& body()const{return m_body;}
    const std::string& reason()const{return m_reason;}
    const MapType& headers()const{return m_headers;}
    void status(HttpStatus _status){m_status=_status;}
    void version(uint8_t _version){m_version=_version;}
    void set_keep_alive(bool keep_alive){m_is_keep_alive=keep_alive;}
    void body(std::string_view _body){m_body=_body;}
    void reason(std::string_view _reason){m_reason=_reason;}
    void header(const MapType& _headers){m_headers=_headers;}

    std::string get_header(const std::string& key,const std::string& def="")const;
    void set_header(const std::string& key,const std::string& value);
    void del_header(const std::string& key);
    bool has_header(const std::string& key,std::string* value=nullptr)const;

    const std::vector<Cookie>& cookies()const{return m_cookies;}
    void cookies(const std::vector<Cookie>& _cookies){m_cookies=_cookies;}
    std::string get_cookie(const std::string& name,const std::string& def="")const;
    void set_cookie(const std::string& name,const std::string& value);
    void set_cookie(const Cookie& cookie);
    void del_cookie(const std::string& name);
    bool has_cookie(const std::string& name,std::string* value=nullptr)const;

    template<class T>
    bool cookie_as(const std::string& name,T& val){
        std::string v;
        if(!has_cookie(name,&v)){
            return false;
        }
        try{
            val=boost::lexical_cast<T>(v);
            return true;
        }
        catch(...){}
        return false;
    }

    template<class T>
    T get_cookie_as(const std::string& name,const T& def=T()){
        std::string v=get_cookie(name);
        if(v.empty()){
            return def;
        }
        try{
            return boost::lexical_cast<T>(v);
        }
        catch(...){}
        return def;
    }

    template<class T>
    bool header_as(const std::string& key,T& val){
        return get_as(m_headers,key,val);
    }

    template<class T>
    T get_header_as(const std::string& key,const T& def=T()){
        return ret_get_as(m_headers,key,def);
    }

private:
    template<class T>
    bool get_as(const MapType& m,const std::string& key,T& val){
        auto it=m.find(key);
        if(it==m.end()){
            return false;
        }
        try{
            val=boost::lexical_cast<T>(it->second);
            return true;
        }
        catch(...){}
        return false;
    }
    template<class T>
    T ret_get_as(const MapType& m,const std::string&  key,const T& def=T()){
        auto it=m.find(key);
        if(it==m.end()){
            return def;
        }
        try{
            return boost::lexical_cast<T>(it->second);
        }
        catch(...){}
        return def;
    }

    HttpStatus m_status;
    uint8_t m_version;
    bool m_is_keep_alive;

    std::string m_body;
    std::string m_reason;

    MapType m_headers;
    std::vector<Cookie> m_cookies;
};
std::ostream& operator<<(std::ostream& os,const HttpResponse& hr);

enum class HttpResult{
    OK,
    PARSE_ERROR,
    TIMEOUT,
    INTERRUPTED,
    READ_ERROR,
    WRITE_ERROR,
    CLOSED
};

} // namespace http
} // namespace fox
