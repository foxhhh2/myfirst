#pragma once

#include <vector>
#include <memory>
#include <functional>
#include "server/iomanager.h"
#include "server/socket.h"
#include "server/address.h"

namespace fox{

class TcpServer:public std::enable_shared_from_this<TcpServer>{
public:
    TcpServer(const TcpServer& other)=delete;
    TcpServer& operator=(const TcpServer& other)=delete;
    TcpServer(IOManager* worker=IOManager::GetThis(),IOManager* accept_worker=IOManager::GetThis());
    virtual ~TcpServer();

    uint64_t read_timeout()const{return m_read_timeout;}
    const std::string& name()const{return m_name;}
    void read_timeout(uint64_t timeout){m_read_timeout=timeout;}
    void name(std::string_view _name){m_name=_name;}
    bool is_stop(){return m_isstop;}

    virtual bool bind(std::shared_ptr<Address> addr);
    virtual void bind(std::vector<std::shared_ptr<Address>> addrs,std::vector<std::shared_ptr<Address>>& fails);
    virtual void start();
    virtual bool stop();

protected:
    virtual Task<> handle_client(std::shared_ptr<Socket> client,std::shared_ptr<TcpServer> save);
    virtual Task<> accept(std::shared_ptr<Socket> sock,std::shared_ptr<TcpServer> save);

    IOManager* m_worker;
    IOManager* m_accept_worker;

private:
    std::vector<std::shared_ptr<Socket>> m_socks;
    std::string m_name="fox/1.0.0";
    uint64_t m_read_timeout=0;
    bool m_isstop=true;
};
    
} // namespace fox
