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
        auto req=co_await session.recv_request();
        if(!req){
            LOG_WARN(g_logger)<<"recv http requst failed "<<"errno="<<errno<<": "<<strerror(errno)<<" "<<session.request_parser().getError();
            co_return;
        }
        else{
            if(session.request_parser().hasError()){
                continue;
            }
            is_keep_alive=req->is_keep_alive();
            HttpResponse rep(0x11,m_is_keep_alive&&is_keep_alive);
            rep.body("hello fox");
            int send_size=co_await session.send_response(rep);
            if(send_size<=0){
                if(errno==EPIPE||errno==ECONNRESET){
                    LOG_WARN(g_logger)<<"HttpServer::handle_client: "<<client->remote_address()<<" closed";
                    break;
                }
            }
        }
    }while(m_is_keep_alive&&is_keep_alive);
    co_return;
}

} // namespace http
} // namespace fox
