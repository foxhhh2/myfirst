#include "server/http/http_session.h"
#include "server/http/http_parser.h"

namespace fox{
namespace http{

HttpSession::HttpSession(std::shared_ptr<Socket> sock,bool owner):SockStream(sock,owner){}

Task<const HttpRequest*> HttpSession::recv_request(){
    m_requst_parser.reset();
    char data[4096];
    while(true){
        int rd_len=co_await read(data,4096);
        if(rd_len<=0){
            if(rd_len==0){
                LOG_INFO(g_logger)<<"HttpServer::handle_client: "<<m_sock->remote_address()<<" closed";
            }
            co_return nullptr;
        }
        if(m_requst_parser.execute(data,rd_len)){
            LOG_ERROR(g_logger)<<"requst parse error: "<<m_requst_parser.getError();
            co_return &m_requst_parser.getData();
        }
        if(m_requst_parser.isFinished()){
            co_return &m_requst_parser.getData();
        }
    }
}

Task<int> HttpSession::send_response(const HttpResponse& response){
    std::stringstream ss;
    ss<<response;
    std::string s=std::move(ss).str();
    co_return co_await write_fixed(s.c_str(),s.size());
}

} // namespace http
} // namespace fox
