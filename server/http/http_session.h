#pragma once

#include "server/socket_stream.h"
#include "server/http/http.h"
#include "server/http/http_parser.h"

namespace fox{
namespace http{

class HttpSession:public SockStream{
public:
    HttpSession(std::shared_ptr<Socket> sock,bool owner=true);

    const HttpRequestParser& request_parser(){return m_requst_parser;}

    const HttpRequest* recv_request();
    int send_response(const HttpResponse& response);

private:
    HttpRequestParser m_requst_parser;
    HttpResponseParser m_response_parser;
};

} // namespace http
} // namespace fox
