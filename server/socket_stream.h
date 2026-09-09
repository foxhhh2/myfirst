#pragma once

#include "server/stream.h"
#include "server/socket.h"

namespace fox{

class SockStream:public Stream{
public:
    SockStream(std::shared_ptr<Socket> sock,bool owner=true);
    ~SockStream();

    Task<int> read(void* _buf,size_t length)override;
    Task<int> read(std::shared_ptr<ByteArray> ba,size_t length)override;
    Task<int> write(const void* _buf,size_t length)override;
    Task<int> write(std::shared_ptr<ByteArray> ba,size_t length)override;
    void close()override;

    std::shared_ptr<Socket> get_socket(){return m_sock;}
    bool is_connected(){return m_sock&&m_sock->is_connected();}

protected:
    std::shared_ptr<Socket> m_sock;
    bool m_owner;
};
    
} // namespace fox
