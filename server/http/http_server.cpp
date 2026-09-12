#include "server/http/http_server.h"
#include "server/log.h"

namespace fox{
namespace http{

std::shared_ptr<Logger> g_logger=LOGGER("system");

HttpServer::HttpServer(bool keep_alive,IOManager* worker,IOManager* accept_worker):
    TcpServer(worker,accept_worker),
    m_is_keep_alive(keep_alive),
    m_dispatch(std::make_shared<ServletDispatch>()){}

Task<> HttpServer::handle_client(std::shared_ptr<Socket> client,std::shared_ptr<TcpServer> save){
    std::shared_ptr<HttpSession> session(std::make_shared<HttpSession>(client));
    bool is_keep_alive=true;
    do{
        auto rd=co_await session->recv_request();
        auto req=session->get_requst();
        if(rd!=HttpResult::OK){
            if(rd==HttpResult::PARSE_ERROR){
                LOG_INFO(g_logger)<<"HttpServer::handle_client: parser error: "<<session->get_parser().getError();
            }
            else if(rd==HttpResult::CLOSED&&Socket::m_rd_err!=ECONNRESET){
                LOG_INFO(g_logger)<<*client->remote_address()<<" closed";
                co_return;
            }
            else{
                LOG_WARN(g_logger)<<"recv http requst failed "<<"errno="<<errno<<": "<<strerror(errno)<<" "<<session->get_parser().getError();
                co_return;
            }
        }
        else{
            is_keep_alive=req->is_keep_alive();
            std::shared_ptr<HttpResponse> rep(std::make_shared<HttpResponse>(0x11,m_is_keep_alive&&is_keep_alive));
            m_dispatch->handle(session->get_requst(),rep,session);
            auto sd=co_await session->send_response(*rep);
            if(sd!=HttpResult::OK){
                if(errno==EPIPE||errno==ECONNRESET){
                    LOG_WARN(g_logger)<<*client->remote_address()<<" closed";
                }
                else{
                    LOG_WARN(g_logger)<<"recv http requst failed "<<"errno="<<errno<<": "<<strerror(errno)<<" "<<session->get_parser().getError();
                }
                co_return;
            }
        }
    }while(m_is_keep_alive&&is_keep_alive);
    co_return;
}

} // namespace http
} // namespace fox
