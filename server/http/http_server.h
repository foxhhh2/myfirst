#pragma once

#include "server/http/http_session.h"
#include "server/tcp_server.h"

namespace fox{
namespace http{

class HttpServer:public TcpServer{
public:
    HttpServer(bool keep_alive=true,IOManager* worker=IOManager::GetThis(),IOManager* accept_worker=IOManager::GetThis());

protected:
    Task<> handle_client(std::shared_ptr<Socket> client,std::shared_ptr<TcpServer> save)override;

private:
    bool m_is_keep_alive;
};
    
} // namespace http
} // namespace fox
