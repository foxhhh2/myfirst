#pragma once

#include "server/socket_stream.h"
#include "server/http/http.h"
#include "server/http/http_parser.h"

namespace fox{
namespace http{

class HttpConnection:public SockStream{
public:
    HttpConnection(std::shared_ptr<Socket> sock,bool owner=true);

    const HttpResponseParser& get_response_parser()const{return m_response_parser;}
    const std::shared_ptr<HttpResponse>& get_response()const{return m_response_parser.getData();}

    Task<HttpResult> recv_response();
    Task<HttpResult> send_requst(const HttpRequest& requst);

private:
    HttpResponseParser m_response_parser;
};

} // namespace http
} // namespace fox
