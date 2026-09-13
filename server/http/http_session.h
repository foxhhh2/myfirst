#pragma once

#include "server/socket_stream.h"
#include "server/http/http.h"
#include "server/http/http_parser.h"

namespace fox{
namespace http{

class HttpSession:public SockStream{
public:
    HttpSession(std::shared_ptr<Socket> sock,bool owner=true);

    const HttpRequestParser& get_requst_parser()const{return m_requst_parser;}
    const std::shared_ptr<HttpRequest>& get_requst()const{return m_requst_parser.getData();}

    Task<HttpResult> recv_request();
    Task<HttpResult> send_response(const HttpResponse& response);

private:
    HttpRequestParser m_requst_parser;
};

} // namespace http
} // namespace fox
