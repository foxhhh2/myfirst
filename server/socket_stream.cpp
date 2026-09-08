#include <vector>
#include "server/socket_stream.h"

namespace fox{

SockStream::SockStream(std::shared_ptr<Socket> sock,bool owner):m_sock(sock),m_owner(owner){}

SockStream::~SockStream(){
    if(m_sock&&m_sock){
        m_sock->close();
    }
}

int SockStream::read(void* _buf,size_t length){
    if(!is_connected()){
        return -1;
    }
    return m_sock->recv(_buf,length);
}

int SockStream::read(std::shared_ptr<ByteArray> ba,size_t length){
    if(!is_connected()){
        return -1;
    }
    std::vector<iovec> iovs;
    ba->get_buf(iovs,length,ByteArray::cur);
    int ret=m_sock->recv(&iovs[0],iovs.size());
    if(ret>0){
        ba->seek(ret,ByteArray::cur);
    }
    return ret;
}

int SockStream::write(const void* _buf,size_t length){
    if(!is_connected()){
        return -1;
    }
    return m_sock->send(_buf,length);
}

int SockStream::write(std::shared_ptr<ByteArray> ba,size_t length){
    if(!is_connected()){
        return -1;
    }
    std::vector<iovec> iovs;
    ba->get_buf(iovs,length);
    int ret=m_sock->send(&iovs[0],iovs.size());
    if(ret>0){
        ba->seek(ret,ByteArray::cur);
    }
    return ret;
}

void SockStream::close(){
    if(m_sock){
        m_sock->close();
    }
}
    
} // namespace fox
