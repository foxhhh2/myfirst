#pragma once

#include "server/http/http_session.h"
#include "server/tcp_server.h"
#include "server/http/servlet.h"

namespace fox{
namespace http{

class HttpServer:public TcpServer{
public:
    HttpServer(bool keep_alive=true,IOManager* worker=IOManager::GetThis(),IOManager* accept_worker=IOManager::GetThis());

    std::shared_ptr<ServletDispatch> get_dispatch()const{return m_dispatch;}
    void set_dispatch(std::shared_ptr<ServletDispatch> dispatch){m_dispatch=dispatch;}

protected:
    Task<> handle_client(std::shared_ptr<Socket> client,std::shared_ptr<TcpServer> save)override;

private:
    std::shared_ptr<ServletDispatch> m_dispatch;
    bool m_is_keep_alive;
};
    
} // namespace http
} // namespace fox
