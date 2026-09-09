#include "server/http/http_server.h"
#include "server/log.h"

namespace fox{
namespace http{

std::shared_ptr<Logger> g_logger=LOGGER("system");

HttpServer::HttpServer(bool keep_alive,IOManager* worker,IOManager* accept_worker):TcpServer(worker,accept_worker),m_is_keep_alive(keep_alive){}

Task<> HttpServer::handle_client(std::shared_ptr<Socket> client){
    HttpSession session(client);
    do{
        auto req=co_await session.recv_request();
        if(!req){
            if(errno==EAGAIN||errno==EWOULDBLOCK){
                m_worker->addEvent(client->socket_fd(),IOManager::READ,std::bind(&HttpServer::handle_client,std::dynamic_pointer_cast<HttpServer>(shared_from_this()),client));
                break;
            }
            LOG_WARN(g_logger)<<"recv http requst failed "<<"errno="<<errno<<": "<<strerror(errno)<<" "<<session.request_parser().getError();
            co_return;
        }
        HttpResponse rep(0x11,!m_is_keep_alive||req->is_close());
        rep.body("hello fox");
        session.send_response(rep);
    }while(m_is_keep_alive);
}

} // namespace http
} // namespace fox
