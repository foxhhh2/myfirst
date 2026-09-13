#include "server/http/http_parser.h"

namespace fox{
namespace http{

// llhttp 的 method 枚举与 HttpMethod 枚举前 34 项(0~33)顺序完全一致, 直接映射;
// 其余(RTSP 扩展方法)一律映射为 UNKNOW。
HttpMethod toHttpMethod(uint8_t meth){
    if(meth<=33){
        return static_cast<HttpMethod>(meth);
    }
    return HttpMethod::UNKNOW;
}

int hexValue(char c){
    if(c>='0'&&c<='9') return c-'0';
    if(c>='a'&&c<='f') return c-'a'+10;
    if(c>='A'&&c<='F') return c-'A'+10;
    return -1;
}

// 百分号解码, 并把 '+' 转成空格(application/x-www-form-urlencoded)。
std::string urlDecode(const std::string& str){
    std::string out;
    out.reserve(str.size());
    for(size_t i=0;i<str.size();++i){
        char c=str[i];
        if(c=='%'&&i+2<str.size()){
            int hi=hexValue(str[i+1]);
            int lo=hexValue(str[i+2]);
            if(hi>=0&&lo>=0){
                out.push_back(static_cast<char>((hi<<4)|lo));
                i+=2;
                continue;
            }
        }else if(c=='+'){
            out.push_back(' ');
            continue;
        }
        out.push_back(c);
    }
    return out;
}

// 把 request-target 拆成 path/query/fragment。
void splitUrl(const std::string& url,std::string& path,std::string& query,std::string& fragment){
    size_t q=url.find('?');
    size_t f=url.find('#');
    if(q==std::string::npos&&f==std::string::npos){
        path=url;
        return;
    }
    if(q!=std::string::npos){
        path=url.substr(0,q);
        if(f!=std::string::npos&&f>q){
            query=url.substr(q+1,f-q-1);
            fragment=url.substr(f+1);
        }else{
            query=url.substr(q+1);
        }
    }else{
        path=url.substr(0,f);
        fragment=url.substr(f+1);
    }
}

// 解析 query 字符串为参数表: k1=v1&k2=v2, 键值做 url 解码。
void parseParams(const std::string& query,HttpRequest::MapType& params){
    size_t start=0;
    while(start<=query.size()){
        size_t amp=query.find('&',start);
        std::string kv=(amp==std::string::npos)
            ?query.substr(start):query.substr(start,amp-start);
        if(!kv.empty()){
            size_t eq=kv.find('=');
            if(eq==std::string::npos){
                params[urlDecode(kv)]=std::string();
            }else{
                params[urlDecode(kv.substr(0,eq))]=urlDecode(kv.substr(eq+1));
            }
        }
        if(amp==std::string::npos) break;
        start=amp+1;
    }
}

// 解析 Cookie 头: k1=v1; k2=v2。
void parseCookies(const std::string& cookie,HttpRequest::MapType& cookies){
    size_t start=0;
    while(start<=cookie.size()){
        size_t semi=cookie.find(';',start);
        std::string kv=(semi==std::string::npos)
            ?cookie.substr(start):cookie.substr(start,semi-start);
        size_t first=kv.find_first_not_of(" \t");
        if(first!=std::string::npos){
            kv=kv.substr(first);
        }
        if(!kv.empty()){
            size_t eq=kv.find('=');
            std::string key=(eq==std::string::npos)?kv:kv.substr(0,eq);
            std::string val=(eq==std::string::npos)?std::string():kv.substr(eq+1);
            cookies[key]=val;
        }
        if(semi==std::string::npos) break;
        start=semi+1;
    }
}

// 解析单个 Set-Cookie 值: "name=value; Path=/; HttpOnly" -> 填充 Cookie(含属性)。
void parseSetCookie(const std::string& str,Cookie& cookie){
    size_t semi=str.find(';');
    std::string kv=(semi==std::string::npos)?str:str.substr(0,semi);

    size_t first=kv.find_first_not_of(" \t");
    if(first==std::string::npos){
        return;
    }
    size_t last=kv.find_last_not_of(" \t");
    kv=kv.substr(first,last-first+1);

    size_t eq=kv.find('=');
    if(eq==std::string::npos){
        cookie.name=kv;
    }
    else{
        cookie.name=kv.substr(0,eq);
        cookie.value=kv.substr(eq+1);
        if(cookie.value.size()>=2&&cookie.value.front()=='"'&&cookie.value.back()=='"'){
            cookie.value=cookie.value.substr(1,cookie.value.size()-2);
        }
    }

    if(semi!=std::string::npos){
        size_t start=semi+1;
        while(start<=str.size()){
            size_t next=str.find(';',start);
            std::string attr=(next==std::string::npos)?str.substr(start):str.substr(start,next-start);

            size_t af=attr.find_first_not_of(" \t");
            if(af!=std::string::npos){
                attr=attr.substr(af);
                size_t al=attr.find_last_not_of(" \t");
                if(al!=std::string::npos){
                    attr=attr.substr(0,al+1);
                }
            }

            if(!attr.empty()){
                size_t aeq=attr.find('=');
                std::string aname=(aeq==std::string::npos)?attr:attr.substr(0,aeq);
                std::string aval=(aeq==std::string::npos)?std::string():attr.substr(aeq+1);
                if(strcasecmp(aname.c_str(),"path")==0) cookie.path=aval;
                else if(strcasecmp(aname.c_str(),"domain")==0) cookie.domain=aval;
                else if(strcasecmp(aname.c_str(),"expires")==0) cookie.expires=aval;
                else if(strcasecmp(aname.c_str(),"max-age")==0){
                    try{ cookie.max_age=boost::lexical_cast<int64_t>(aval); }
                    catch(...){ cookie.max_age=-1; }
                }
                else if(strcasecmp(aname.c_str(),"secure")==0) cookie.secure=true;
                else if(strcasecmp(aname.c_str(),"httponly")==0) cookie.http_only=true;
                else if(strcasecmp(aname.c_str(),"samesite")==0) cookie.same_site=aval;
            }

            if(next==std::string::npos) break;
            start=next+1;
        }
    }
}

//========================== HttpRequestParser =================================
HttpRequestParser::HttpRequestParser():m_data(std::make_shared<HttpRequest>()),m_error(false),m_finished(false){
    llhttp_settings_init(&m_settings);
    m_settings.on_message_begin=HttpRequestParser::on_message_begin;
    m_settings.on_url=HttpRequestParser::on_url;
    m_settings.on_header_field=HttpRequestParser::on_header_field;
    m_settings.on_header_value=HttpRequestParser::on_header_value;
    m_settings.on_header_value_complete=HttpRequestParser::on_header_value_complete;
    m_settings.on_headers_complete=HttpRequestParser::on_headers_complete;
    m_settings.on_body=HttpRequestParser::on_body;
    m_settings.on_message_complete=HttpRequestParser::on_message_complete;
    llhttp_init(&m_parser,HTTP_REQUEST,&m_settings);
    m_parser.data=this;
}

void HttpRequestParser::reset(){
    llhttp_init(&m_parser,HTTP_REQUEST,&m_settings);
    m_parser.data=this;
    m_url.clear();
    m_field.clear();
    m_value.clear();
    m_body.clear();
    m_error_str.clear();
    m_error=false;
    m_finished=false;
    m_data=std::make_shared<HttpRequest>();
}

int HttpRequestParser::execute(const char* data,size_t len){
    llhttp_errno_t err=llhttp_execute(&m_parser,data,len);
    if(err!=HPE_OK&&err!=HPE_PAUSED){
        m_error=true;
        m_error_str=llhttp_errno_name(err);
        const char* reason=llhttp_get_error_reason(&m_parser);
        if(reason&&*reason){
            m_error_str+=": ";
            m_error_str+=reason;
        }
    }
    return err==HPE_OK||err==HPE_PAUSED ? 0 : static_cast<int>(err);
}

int HttpRequestParser::on_message_begin(llhttp_t* parser){
    return 0;
}

int HttpRequestParser::on_url(llhttp_t* parser,const char* at,size_t length){
    HttpRequestParser* self=static_cast<HttpRequestParser*>(parser->data);
    self->m_url.append(at,length);
    return 0;
}

int HttpRequestParser::on_header_field(llhttp_t* parser,const char* at,size_t length){
    HttpRequestParser* self=static_cast<HttpRequestParser*>(parser->data);
    self->m_field.append(at,length);
    return 0;
}

int HttpRequestParser::on_header_value(llhttp_t* parser,const char* at,size_t length){
    HttpRequestParser* self=static_cast<HttpRequestParser*>(parser->data);
    self->m_value.append(at,length);
    return 0;
}

int HttpRequestParser::on_header_value_complete(llhttp_t* parser){
    HttpRequestParser* self=static_cast<HttpRequestParser*>(parser->data);
    self->m_data->set_header(self->m_field,self->m_value);
    self->m_field.clear();
    self->m_value.clear();
    return 0;
}

int HttpRequestParser::on_headers_complete(llhttp_t* parser){
    HttpRequestParser* self=static_cast<HttpRequestParser*>(parser->data);

    self->m_data->method(toHttpMethod(llhttp_get_method(parser)));
    uint8_t major=llhttp_get_http_major(parser);
    uint8_t minor=llhttp_get_http_minor(parser);
    self->m_data->version(static_cast<uint8_t>((major<<4)|minor));
    self->m_data->set_keep_alive(llhttp_should_keep_alive(parser));

    std::string path,query,fragment;
    splitUrl(self->m_url,path,query,fragment);
    if(path.empty()){
        path="/";
    }
    self->m_data->path(path);
    self->m_data->query(query);
    self->m_data->fragment(fragment);

    if(!query.empty()){
        HttpRequest::MapType params;
        parseParams(query,params);
        self->m_data->params(params);
    }
    std::string cookie;
    if(self->m_data->has_header("Cookie",&cookie)&&!cookie.empty()){
        HttpRequest::MapType cookies;
        parseCookies(cookie,cookies);
        self->m_data->cookie(cookies);
    }
    return 0;
}

int HttpRequestParser::on_body(llhttp_t* parser,const char* at,size_t length){
    HttpRequestParser* self=static_cast<HttpRequestParser*>(parser->data);
    uint64_t max=g_http_request_max_body_size->getValue();
    if(max>0 && self->m_body.size()+length>max){
        llhttp_set_error_reason(parser,"request body size exceeds limit");
        return HPE_USER;
    }
    self->m_body.append(at,length);
    return 0;
}

int HttpRequestParser::on_message_complete(llhttp_t* parser){
    HttpRequestParser* self=static_cast<HttpRequestParser*>(parser->data);
    if(!self->m_body.empty()){
        self->m_data->body(self->m_body);
    }
    self->m_finished=true;
    return HPE_PAUSED;
}


//========================== HttpResponseParser ================================
HttpResponseParser::HttpResponseParser():m_data(std::make_shared<HttpResponse>()),m_error(false),m_finished(false){
    llhttp_settings_init(&m_settings);
    m_settings.on_message_begin=HttpResponseParser::on_message_begin;
    m_settings.on_status=HttpResponseParser::on_status;
    m_settings.on_header_field=HttpResponseParser::on_header_field;
    m_settings.on_header_value=HttpResponseParser::on_header_value;
    m_settings.on_header_value_complete=HttpResponseParser::on_header_value_complete;
    m_settings.on_headers_complete=HttpResponseParser::on_headers_complete;
    m_settings.on_body=HttpResponseParser::on_body;
    m_settings.on_message_complete=HttpResponseParser::on_message_complete;
    llhttp_init(&m_parser,HTTP_RESPONSE,&m_settings);
    m_parser.data=this;
}

void HttpResponseParser::reset(){
    llhttp_init(&m_parser,HTTP_RESPONSE,&m_settings);
    m_parser.data=this;
    m_status.clear();
    m_field.clear();
    m_value.clear();
    m_body.clear();
    m_error_str.clear();
    m_error=false;
    m_finished=false;
    m_data=std::make_shared<HttpResponse>();
}

int HttpResponseParser::execute(const char* data,size_t len){
    llhttp_errno_t err=llhttp_execute(&m_parser,data,len);
    if(err!=HPE_OK&&err!=HPE_PAUSED){
        m_error=true;
        m_error_str=llhttp_errno_name(err);
        const char* reason=llhttp_get_error_reason(&m_parser);
        if(reason&&*reason){
            m_error_str+=": ";
            m_error_str+=reason;
        }
    }
    return err==HPE_OK||err==HPE_PAUSED ? 0 : static_cast<int>(err);
}

int HttpResponseParser::on_message_begin(llhttp_t* parser){
    return 0;
}

int HttpResponseParser::on_status(llhttp_t* parser,const char* at,size_t length){
    HttpResponseParser* self=static_cast<HttpResponseParser*>(parser->data);
    self->m_status.append(at,length);
    return 0;
}

int HttpResponseParser::on_header_field(llhttp_t* parser,const char* at,size_t length){
    HttpResponseParser* self=static_cast<HttpResponseParser*>(parser->data);
    self->m_field.append(at,length);
    return 0;
}

int HttpResponseParser::on_header_value(llhttp_t* parser,const char* at,size_t length){
    HttpResponseParser* self=static_cast<HttpResponseParser*>(parser->data);
    self->m_value.append(at,length);
    return 0;
}

int HttpResponseParser::on_header_value_complete(llhttp_t* parser){
    HttpResponseParser* self=static_cast<HttpResponseParser*>(parser->data);
    self->m_data->set_header(self->m_field,self->m_value);
    if(strcasecmp(self->m_field.c_str(),"set-cookie")==0){
        Cookie cookie;
        parseSetCookie(self->m_value,cookie);
        if(!cookie.name.empty()){
            self->m_data->set_cookie(cookie);
        }
    }
    self->m_field.clear();
    self->m_value.clear();
    return 0;
}

int HttpResponseParser::on_headers_complete(llhttp_t* parser){
    HttpResponseParser* self=static_cast<HttpResponseParser*>(parser->data);

    self->m_data->status(static_cast<HttpStatus>(llhttp_get_status_code(parser)));
    self->m_data->reason(self->m_status);
    uint8_t major=llhttp_get_http_major(parser);
    uint8_t minor=llhttp_get_http_minor(parser);
    self->m_data->version(static_cast<uint8_t>((major<<4)|minor));
    self->m_data->set_keep_alive(llhttp_should_keep_alive(parser));
    return 0;
}

int HttpResponseParser::on_body(llhttp_t* parser,const char* at,size_t length){
    HttpResponseParser* self=static_cast<HttpResponseParser*>(parser->data);
    uint64_t max=g_http_response_max_body_size->getValue();
    if(max>0 && self->m_body.size()+length>max){
        llhttp_set_error_reason(parser,"response body size exceeds limit");
        return HPE_USER;
    }
    self->m_body.append(at,length);
    return 0;
}

int HttpResponseParser::on_message_complete(llhttp_t* parser){
    HttpResponseParser* self=static_cast<HttpResponseParser*>(parser->data);
    if(!self->m_body.empty()){
        self->m_data->body(self->m_body);
    }
    self->m_finished=true;
    return HPE_PAUSED;
}


} // namespace http
} // namespace fox
