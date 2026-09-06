#include "server/tcp_server.h"
#include "server/config.h"
#include "server/log.h"

namespace fox{

static std::shared_ptr<Logger> g_logger=LOGGER("system");

static std::shared_ptr<ConfigVar<uint64_t>> g_tcp_server_read_timeout=
    Config::Lookup<uint64_t>("tcp_server.read_timeout",120000UL,"tcp server read timeout");
static std::shared_ptr<ConfigVar<uint64_t>> g_tcp_server_accept_sleep=
    Config::Lookup<uint64_t>("tcp_server.accept_sleep",5000UL,"tcp server accept sleep time");

TcpServer::TcpServer(IOManager* worker,IOManager* accept_worker):
    m_worker(worker),
    m_accept_worker(accept_worker),
    m_read_timeout(g_tcp_server_read_timeout->getValue()),
    m_accept_sleep(g_tcp_server_accept_sleep->getValue()){}

TcpServer::~TcpServer(){
    stop();
}

bool TcpServer::bind(std::shared_ptr<Address> addr){
    auto sock=Socket::GetTCP(addr->getFamily());
    if(!sock->bind(addr)||!sock->listen()){
        return false;
    }
    LOG_INFO(g_logger)<<"server bind success: "<<*sock;
    m_socks.push_back(sock);
    return true;
}

void TcpServer::bind(std::vector<std::shared_ptr<Address>> addrs,std::vector<std::shared_ptr<Address>>& fails){
    for(auto& i:addrs){
        auto sock=Socket::GetTCP(i->getFamily());
        if(!sock->bind(i)||!sock->listen()){
            fails.push_back(i);
            continue;
        }
        m_socks.push_back(sock);
    }
    for(auto& i:m_socks){
        LOG_INFO(g_logger)<<"server bind success: "<<*i;
    }
}

void TcpServer::start(){
    if(!m_isstop){
        return;
    }
    m_isstop=false;
    for(auto& i:m_socks){
        m_accept_worker->addEvent(i->socket_fd(),IOManager::READ,std::bind(&TcpServer::accept,shared_from_this(),i));
    }
}

bool TcpServer::stop(){
    m_isstop=true;
    for(auto& i:m_socks){
        i->cancel_all();
        i->close();
    }
    m_socks.clear();
    return true;
}

void TcpServer::handle_client(std::shared_ptr<Socket> client){
    LOG_INFO(g_logger)<<"handle client: "<<*client;
}

void TcpServer::accept(std::shared_ptr<Socket> sock){
    while(m_isstop==false){
        auto client=sock->accept();
        if(client){
            client->set_recv_timeout(m_read_timeout);
            m_worker->schedule(std::bind(&TcpServer::handle_client,shared_from_this(),client));
        }
        else{
            if(errno!=EAGAIN&&errno!=EWOULDBLOCK){
                LOG_ERROR(g_logger)<<"socket accept failed errno="<<errno<<": "<<strerror(errno);
                continue;
            }
            break;
        }
    }
    if(m_isstop==false){
        m_accept_worker->addEvent(sock->socket_fd(),IOManager::READ,std::bind(&TcpServer::accept,shared_from_this(),sock));
    }
}
    
} // namespace fox
