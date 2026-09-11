#include "server/http/http_server.h"
#include "server/log.h"

namespace fox{
namespace http{

std::shared_ptr<Logger> g_logger=LOGGER("system");

HttpServer::HttpServer(bool keep_alive,IOManager* worker,IOManager* accept_worker):TcpServer(worker,accept_worker),m_is_keep_alive(keep_alive){}

Task<> HttpServer::handle_client(std::shared_ptr<Socket> client,std::shared_ptr<TcpServer> save){
    HttpSession session(client);
    bool is_keep_alive=true;
    do{
        auto rd=co_await session.recv_request();
        const HttpRequest& req=session.get_requst();
        if(rd!=HttpResult::OK){
            if(rd==HttpResult::PARSE_ERROR){
                LOG_INFO(g_logger)<<"HttpServer::handle_client: parser error: "<<session.get_parser().getError();
            }
            else if(rd==HttpResult::CLOSED&&Socket::m_rd_err!=ECONNRESET){
                LOG_INFO(g_logger)<<*client->remote_address()<<" closed";
            }
            else{
                LOG_WARN(g_logger)<<"recv http requst failed "<<"errno="<<errno<<": "<<strerror(errno)<<" "<<session.get_parser().getError();
            }
            co_return;
        }
        else{
            is_keep_alive=req.is_keep_alive();
            HttpResponse rep(0x11,m_is_keep_alive&&is_keep_alive);
            rep.body("hello fox");
            auto sd=co_await session.send_response(rep);
            if(sd!=HttpResult::OK){
                if(errno==EPIPE||errno==ECONNRESET){
                    LOG_WARN(g_logger)<<*client->remote_address()<<" closed";
                }
                else{
                    LOG_WARN(g_logger)<<"recv http requst failed "<<"errno="<<errno<<": "<<strerror(errno)<<" "<<session.get_parser().getError();
                }
                co_return;
            }
        }
    }while(m_is_keep_alive&&is_keep_alive);
    co_return;
}

} // namespace http
} // namespace fox
