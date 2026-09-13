#include "server/http/http_connection.h"
#include "server/http/http_parser.h"

namespace fox{
namespace http{

HttpConnection::HttpConnection(std::shared_ptr<Socket> sock,bool owner):SockStream(sock,owner){}

Task<HttpResult> HttpConnection::recv_response(){
    m_response_parser.reset();
    char data[4096];
    while(true){
        int rd_len=co_await read(data,4096);
        if(rd_len<0){
            if(Socket::m_rd_err==EINTR||Socket::m_rd_err==ECONNABORTED){
                co_return HttpResult::INTERRUPTED;
            }
            else if(Socket::m_rd_err==ECONNRESET){
                co_return HttpResult::CLOSED;
            }
            co_return HttpResult::READ_ERROR;
        }
        else if(rd_len==0){
            co_return HttpResult::CLOSED;
        }
        if(m_response_parser.execute(data,rd_len)){
            co_return HttpResult::PARSE_ERROR;
        }
        if(m_response_parser.isFinished()){
            co_return HttpResult::OK;
        }
    }
}

Task<HttpResult> HttpConnection::send_requst(const HttpRequest& requst){
    std::stringstream ss;
    ss<<requst;
    std::string s=std::move(ss).str();
    int wr_len=co_await write_fixed(s.c_str(),s.size());
    if(wr_len<0||(wr_len==0&&s.size()>0)){
        if(Socket::m_wr_err==EPIPE||Socket::m_wr_err==ECONNRESET){
            co_return HttpResult::CLOSED;
        }
        else if(Socket::m_wr_err==EINTR||Socket::m_wr_err==ECONNABORTED){
            co_return HttpResult::INTERRUPTED;
        }
        co_return HttpResult::WRITE_ERROR;
    }
    co_return HttpResult::OK;
}

} // namespace http
} // namespace fox
