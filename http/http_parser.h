#pragma once

#include <memory>
#include <string>
#include <llhttp.h>
#include "http/http.h"

namespace fox{
namespace http{

// 基于 llhttp 的请求解析器。将原始 HTTP 请求字节流增量解析成 HttpRequest。
//
// 用法:
//   HttpRequestParser parser;
//   parser.execute(data, len);          // 可多次喂入分片数据
//   if(parser.hasError()) ...           // 解析出错
//   else if(parser.isFinished()) {      // 一条完整消息解析完成
//       HttpRequest& req = parser.getData();
//   }
class HttpRequestParser{
public:
    using ptr=std::shared_ptr<HttpRequestParser>;

    HttpRequestParser();

    // 喂入数据。返回 0 表示正常(可能还需要更多数据, 用 isFinished() 判断),
    // 非 0 表示 llhttp 错误码(hasError() 为 true)。
    int execute(const char* data,size_t len);

    bool isFinished()const{return m_finished;}
    bool hasError()const{return m_error;}

    HttpRequest& getData(){return m_data;}
    const HttpRequest& getData()const{return m_data;}

    const std::string& getError()const{return m_error_str;}

private:
    static int on_message_begin(llhttp_t* parser);
    static int on_url(llhttp_t* parser,const char* at,size_t length);
    static int on_header_field(llhttp_t* parser,const char* at,size_t length);
    static int on_header_value(llhttp_t* parser,const char* at,size_t length);
    static int on_header_value_complete(llhttp_t* parser);
    static int on_headers_complete(llhttp_t* parser);
    static int on_body(llhttp_t* parser,const char* at,size_t length);
    static int on_message_complete(llhttp_t* parser);

private:
    llhttp_t m_parser;
    llhttp_settings_t m_settings;
    HttpRequest m_data;

    std::string m_url;      // 累积 request-target
    std::string m_field;    // 当前 header 名
    std::string m_value;    // 当前 header 值
    std::string m_body;     // 累积 body(分片/分块)
    std::string m_error_str;
    bool m_error;
    bool m_finished;
};


// 基于 llhttp 的响应解析器。用法同 HttpRequestParser。
class HttpResponseParser{
public:
    using ptr=std::shared_ptr<HttpResponseParser>;

    HttpResponseParser();

    int execute(const char* data,size_t len);

    bool isFinished()const{return m_finished;}
    bool hasError()const{return m_error;}

    HttpResponse& getData(){return m_data;}
    const HttpResponse& getData()const{return m_data;}

    const std::string& getError()const{return m_error_str;}

private:
    static int on_message_begin(llhttp_t* parser);
    static int on_status(llhttp_t* parser,const char* at,size_t length);
    static int on_header_field(llhttp_t* parser,const char* at,size_t length);
    static int on_header_value(llhttp_t* parser,const char* at,size_t length);
    static int on_header_value_complete(llhttp_t* parser);
    static int on_headers_complete(llhttp_t* parser);
    static int on_body(llhttp_t* parser,const char* at,size_t length);
    static int on_message_complete(llhttp_t* parser);

private:
    llhttp_t m_parser;
    llhttp_settings_t m_settings;
    HttpResponse m_data;

    std::string m_status;   // 累积 reason-phrase
    std::string m_field;
    std::string m_value;
    std::string m_body;
    std::string m_error_str;
    bool m_error;
    bool m_finished;
};


} // namespace http
} // namespace fox
