#include "server/http/http_session.h"
#include "server/http/http_parser.h"

namespace fox{
namespace http{

HttpSession::HttpSession(std::shared_ptr<Socket> sock,bool owner):SockStream(sock,owner){}

const HttpRequest* HttpSession::recv_request(){
    char data[4096];
    int rd_len;
    while((rd_len=read(data,4096))>0){
        if(m_requst_parser.execute(data,rd_len)){
            LOG_ERROR(g_logger)<<"requst parse error: "<<m_requst_parser.getError();
            return nullptr;
        }
        if(m_requst_parser.isFinished()){
            return &m_requst_parser.getData();
        }
    }
    return nullptr;
}

int HttpSession::send_response(const HttpResponse& response){
    std::stringstream ss;
    ss<<response;
    std::string s=std::move(ss).str();
    return write_fixed(s.c_str(),s.size());
}

} // namespace http
} // namespace fox
