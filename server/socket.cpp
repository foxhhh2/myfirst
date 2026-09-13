#include <netinet/in.h>
#include <netinet/tcp.h>
#include "server/socket.h"
#include "server/logdefine.h"
#include "server/macro.h"
#include "server/util.h"

namespace fox{

static std::shared_ptr<ConfigVar<int>> g_repeat_times=
    Config::Lookup<int>("socket.repeat_times",3,"socket repeat times");

std::shared_ptr<ConfigVar<int64_t>> g_connect_timeout=
    Config::Lookup<int64_t>("socket.connect_timeout",-1L,"connect timeout");

static std::shared_ptr<Logger> g_logger=LOGGER("system");

std::shared_ptr<Socket> Socket::GetTCP(int family){
    return std::make_shared<Socket>(family,TCP);
}

std::shared_ptr<Socket> Socket::GetUDP(int family){
    return std::make_shared<Socket>(family,UDP);
}

Socket::Socket(int family,int type,int protocol):m_family(family),m_type(type),m_protocol(protocol){}

Socket::~Socket(){
    close();
}

void Socket::init_sock(){
    int opt=1;
    if(setsockopt(m_sockfd,SOL_SOCKET,SO_REUSEADDR,&opt,sizeof(opt))){
    }
    if(m_type==SOCK_STREAM){
        setsockopt(m_sockfd,IPPROTO_TCP,TCP_NODELAY,&opt,sizeof(opt));
    }
    SetNonblock(m_sockfd);
}

bool Socket::new_sock(){
    m_sockfd=socket(m_family,m_type,m_protocol);
    if(m_sockfd<0)[[unlikely]]{
        LOG_FMT_ERROR(g_logger,"socket(%d,%d,%d) errno=%d: %s",m_family,m_type,m_protocol,errno,strerror(errno));
        return false;
    }
    init_sock();
    return true;
}

bool Socket::init(int sockfd){
    int type;
    socklen_t len=sizeof(type);
    if(getsockopt(sockfd,SOL_SOCKET,SO_TYPE,&type,&len)||fd_closed(sockfd))[[unlikely]]{
        return false;
    }
    m_sockfd=sockfd;
    m_is_connected=true;
    remote_address();
    local_address();
    init_sock();
    return true;
}

int64_t Socket::get_send_timeout(){
    timeval tv;
    socklen_t len=sizeof(timeval);
    if(getsockopt(m_sockfd,SOL_SOCKET,SO_SNDTIMEO,&tv,&len))[[unlikely]]{
        return -1;
    }
    return tv.tv_sec*1000+tv.tv_usec/1000;
}

bool Socket::set_send_timeout(int64_t send_timeout){
    timeval tv{send_timeout/1000,send_timeout%1000*1000};
    return !setsockopt(m_sockfd,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof(timeval));
}

int64_t Socket::get_recv_timeout(){
    timeval tv;
    socklen_t len=sizeof(timeval);
    if(getsockopt(m_sockfd,SOL_SOCKET,SO_RCVTIMEO,&tv,&len))[[unlikely]]{
        return -1;
    }
    return tv.tv_sec*1000+tv.tv_usec/1000;
}

bool Socket::set_recv_timeout(int64_t send_timeout){
    timeval tv{send_timeout/1000,send_timeout%1000*1000};
    return !setsockopt(m_sockfd,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(timeval));
}

bool Socket::get_option(int level,int option,void* res,size_t& len){
    return !getsockopt(m_sockfd,level,option,res,(socklen_t*)&len);
}

bool Socket::set_option(int level,int option,const void* res,size_t len){
    return !setsockopt(m_sockfd,level,option,res,(socklen_t)len);
}

Task<std::shared_ptr<Socket>> Socket::accept(){
    if(m_sockfd<0){
        if(!new_sock()){
            m_acc_err=errno;
            co_return nullptr;
        }
    }

    socklen_t len;
    int accfd=::accept(m_sockfd,nullptr,nullptr);
    if(accfd<0){
        m_acc_err=errno;
        if(errno==EAGAIN||errno==EWOULDBLOCK){
            co_await IOWaiter{m_sockfd,IOManager::READ};
            accfd=::accept(m_sockfd,nullptr,nullptr);
            if(accfd<0){
                m_acc_err=errno;
                if(errno==EINTR||errno==ECONNABORTED||errno==ECONNRESET){
                    goto there;
                }
            }
        }
        else if(errno==EINTR||errno==ECONNABORTED||errno==ECONNRESET){
        there:
            int repeat_times=g_repeat_times->getValue();
            while(repeat_times--){
                accfd=::accept(m_sockfd,nullptr,nullptr);
                if(accfd<0){
                    m_acc_err=errno;
                    if(errno==EINTR||errno==ECONNABORTED||errno==ECONNRESET){
                        continue;
                    }
                }
                break;
            }
            if(accfd<0){
                co_return nullptr;
            }
        }
    }
    std::shared_ptr<Socket> new_sock=std::make_shared<Socket>(m_family,m_type,m_protocol);
    if(new_sock->init(accfd))[[likely]]{
        LOG_INFO(g_logger)<<*new_sock<<": connected";
        co_return new_sock;
    }
    m_acc_err=errno;
    co_return nullptr;
}

bool Socket::bind(const std::shared_ptr<Address> addr){
    if(m_sockfd<0){
        if(!new_sock())[[unlikely]]{
            return false;
        }
    }
    if(m_family!=addr->getAddr()->sa_family){
        LOG_FMT_ERROR(g_logger,"bind sock.family(%d) addr.family(%d) not equal, addr=%s",m_family,addr->getAddr()->sa_family,addr->toString().c_str());
        return false;
    }

    if(::bind(m_sockfd,addr->getAddr(),addr->getAddrLen())){
        LOG_FMT_ERROR(g_logger,"bind(%d) errno=%d: %s",m_sockfd,errno,strerror(errno));
        return false;
    }
    local_address();
    return true;
}

Task<bool> Socket::connect(const std::shared_ptr<Address> addr){
    if(m_sockfd<0){
        if(!new_sock()){
            m_con_err=errno;
            co_return false;
        }
    }
    if(m_family!=addr->getAddr()->sa_family){
        m_con_err=EPROTONOSUPPORT;
        LOG_FMT_ERROR(g_logger,"Socket::connect sock.family(%d) addr.family(%d) not equal, addr=%s",m_family,addr->getAddr()->sa_family,addr->toString().c_str());
        co_return false;
    }

    if(::connect(m_sockfd,addr->getAddr(),addr->getAddrLen())){
        m_con_err=errno;
        if(errno==EINPROGRESS){
            co_await IOWaiter{m_sockfd,IOManager::WRITE};
        }
        else if(errno==EINTR){
            int repeat_times=g_repeat_times->getValue();
            while(repeat_times--){
                if(::connect(m_sockfd,addr->getAddr(),addr->getAddrLen())){
                    m_con_err=errno;
                    if(errno==EINPROGRESS){
                        co_await IOWaiter{m_sockfd,IOManager::WRITE};
                    }
                    else if(errno==EINTR){
                        continue;
                    }
                    else{
                        if(errno!=EISCONN){
                            LOG_ERROR(g_logger)<<"::connect errno errno="<<errno<<": "<<strerror(errno);
                            co_return false;
                        }
                    }
                }
            }
        }
        else{
            if(errno!=EISCONN){
                LOG_ERROR(g_logger)<<"::connect errno errno="<<errno<<": "<<strerror(errno);
                co_return false;
            }
        }
    }
    int error=0;
    socklen_t len=sizeof(error);
    if(getsockopt(m_sockfd,SOL_SOCKET,SO_ERROR,&error,&len)){
        m_con_err=errno;
        co_return false;
    }
    if(error){
        m_con_err=error;
        LOG_ERROR(g_logger)<<"Socket::conncet failed: errno="<<errno<<": "<<strerror(errno);
        co_return false;
    }
    m_is_connected=true;
    remote_address();
    local_address();
    co_return true;
}

bool Socket::listen(int backlog){
    if(m_sockfd<0){
        LOG_FMT_ERROR(g_logger,"listen(%d) error sockfd=%d",backlog,m_sockfd);
        return false;
    }
    
    if(::listen(m_sockfd,backlog))[[unlikely]]{
        LOG_FMT_ERROR(g_logger,"listen(%d,%d) errno=%d: %s",m_sockfd,backlog,errno,strerror(errno));
        return false;
    }
    return true;
}

bool Socket::close(){
    if(m_sockfd<0&&!m_is_connected){
        return true;
    }
    m_is_connected=false;
    if(::close(m_sockfd))[[unlikely]]{
        m_sockfd=-1;
        return false;
    }
    m_sockfd=-1;
    return true;
}

Task<int> Socket::send(const void* buf,size_t length,int flag){
    if(m_is_connected==false){
        m_wr_err=FDNOCONN;
        co_return -1;
    }
    int ret=::send(m_sockfd,buf,length,flag);
    if(ret<0){
        m_wr_err=errno;
        if(errno==EAGAIN||errno==EWOULDBLOCK){
            co_await IOWaiter{m_sockfd,IOManager::WRITE};
            ret=::send(m_sockfd,buf,length,flag);
            if(ret<0){
                m_wr_err=errno;
                if(errno==EINTR){
                    goto there;
                }
            }
            co_return ret;
        }
        else if(errno==EINTR){
        there:
            int repeat_times=g_repeat_times->getValue();
            while(repeat_times--){
                ret=::send(m_sockfd,buf,length,flag);
                if(ret<0){
                    m_wr_err=errno;
                    if(errno==EINTR){
                        continue;
                    }
                }
                co_return ret;
            }
        }
    }
    co_return ret;
}

Task<int> Socket::send(const iovec* buf,size_t length,int flag){
    if(m_is_connected==false){
        m_wr_err=FDNOCONN;
        co_return -1;
    }
    msghdr msg{};
    msg.msg_iov=(iovec*)buf;
    msg.msg_iovlen=length;
    int ret=::sendmsg(m_sockfd,&msg,flag);
    if(ret<0){
        m_wr_err=errno;
        if(errno==EAGAIN||errno==EWOULDBLOCK){
            co_await IOWaiter{m_sockfd,IOManager::WRITE};
            ret=::sendmsg(m_sockfd,&msg,flag);
            if(ret<0){
                m_wr_err=errno;
                if(errno==EINTR){
                    goto there;
                }
            }
            co_return ret;
        }
        else if(errno==EINTR){
        there:
            int repeat_times=g_repeat_times->getValue();
            while(repeat_times--){
                ret=::sendmsg(m_sockfd,&msg,flag);
                if(ret<0){
                    m_wr_err=errno;
                    if(errno==EINTR){
                        continue;
                    }
                }
                co_return ret;
            }
        }
    }
    co_return ret;
}

Task<int> Socket::send_to(const std::shared_ptr<Address> to,const void* buf,size_t length,int flag){
    if(m_is_connected==false){
        m_wr_err=FDNOCONN;
        co_return -1;
    }
    int ret=::sendto(m_sockfd,buf,length,flag,to->getAddr(),to->getAddrLen());
    if(ret<0){
        m_wr_err=errno;
        if(errno==EAGAIN||errno==EWOULDBLOCK){
            co_await IOWaiter{m_sockfd,IOManager::WRITE};
            ret=::sendto(m_sockfd,buf,length,flag,to->getAddr(),to->getAddrLen());
            if(ret<0){
                m_wr_err=errno;
                if(errno==EINTR){
                    goto there;
                }
            }
            co_return ret;
        }
        else if(errno==EINTR){
        there:
            int repeat_times=g_repeat_times->getValue();
            while(repeat_times--){
                ret=::sendto(m_sockfd,buf,length,flag,to->getAddr(),to->getAddrLen());
                if(ret<0){
                    m_wr_err=errno;
                    if(errno==EINTR){
                        continue;
                    }
                }
                co_return ret;
            }
        }
    }
    co_return ret;
}

Task<int> Socket::send_to(const std::shared_ptr<Address> to,const iovec* buf,size_t length,int flag){
    if(m_is_connected==false){
        m_wr_err=FDNOCONN;
        co_return -1;
    }
    msghdr msg{};
    msg.msg_iov=(iovec*)buf;
    msg.msg_iovlen=length;
    msg.msg_name=(void*)(to->getAddr());
    msg.msg_namelen=to->getAddrLen();
    int ret=::sendmsg(m_sockfd,&msg,flag);
    if(ret<0){
        m_wr_err=errno;
        if(errno==EAGAIN||errno==EWOULDBLOCK){
            co_await IOWaiter{m_sockfd,IOManager::WRITE};
            ret=::sendmsg(m_sockfd,&msg,flag);
            if(ret<0){
                m_wr_err=errno;
                if(errno==EINTR){
                    goto there;
                }
            }
            co_return ret;
        }
        else if(errno==EINTR){
        there:
            int repeat_times=g_repeat_times->getValue();
            while(repeat_times--){
                ret=::sendmsg(m_sockfd,&msg,flag);
                if(ret<0){
                    m_wr_err=errno;
                    if(errno==EINTR){
                        continue;
                    }
                }
                co_return ret;
            }
        }
    }
    co_return ret;
}

Task<int> Socket::recv(void* buf,size_t length,int flag){
    if(m_is_connected==false){
        m_rd_err=FDNOCONN;
        co_return -1;
    }
    int ret=::recv(m_sockfd,buf,length,flag);
    if(ret<0){
        m_rd_err=errno;
        if(errno==EAGAIN||errno==EWOULDBLOCK){
            co_await IOWaiter{m_sockfd,IOManager::READ};
            ret=::recv(m_sockfd,buf,length,flag);
            if(ret<0){
                m_rd_err=errno;
                if(errno==EINTR){
                    goto there;
                }
            }
            co_return ret;
        }
        else if(errno==EINTR){
        there:
            int repeat_times=g_repeat_times->getValue();
            while(repeat_times--){
                ret=::recv(m_sockfd,buf,length,flag);
                if(ret<0){
                    m_rd_err=errno;
                    if(errno==EINTR){
                        continue;
                    }
                }
                co_return ret;
            }
        }
    }
    co_return ret;
}

Task<int> Socket::recv(iovec* buf,size_t length,int flag){
    if(m_is_connected==false){
        m_rd_err=FDNOCONN;
        co_return -1;
    }
    msghdr msg{};
    msg.msg_iov=(iovec*)buf;
    msg.msg_iovlen=length;
    int ret=::recvmsg(m_sockfd,&msg,flag);
    if(ret<0){
        m_rd_err=errno;
        if(errno==EAGAIN||errno==EWOULDBLOCK){
            co_await IOWaiter{m_sockfd,IOManager::READ};
            ret=::recvmsg(m_sockfd,&msg,flag);
            if(ret<0){
                m_rd_err=errno;
                if(errno==EINTR){
                    goto there;
                }
            }
            co_return ret;
        }
        else if(errno==EINTR){
        there:
            int repeat_times=g_repeat_times->getValue();
            while(repeat_times--){
                ret=::recvmsg(m_sockfd,&msg,flag);
                if(ret<0){
                    m_rd_err=errno;
                    if(errno==EINTR){
                        continue;
                    }
                }
                co_return ret;
            }
        }
    }
    co_return ret;
}

Task<int> Socket::recv_from(std::shared_ptr<Address> from,char* buf,size_t length,int flag){
    if(m_is_connected==false){
        m_rd_err=FDNOCONN;
        co_return -1;
    }
    socklen_t len=from->getAddrLen();
    int ret=::recvfrom(m_sockfd,buf,length,flag,(sockaddr*)from->getAddr(),&len);
    if(ret<0){
        m_rd_err=errno;
        if(errno==EAGAIN||errno==EWOULDBLOCK){
            co_await IOWaiter{m_sockfd,IOManager::READ};
            ret=::recvfrom(m_sockfd,buf,length,flag,(sockaddr*)from->getAddr(),&len);
            if(ret<0){    
                m_rd_err=errno;
                if(errno==EINTR){
                    goto there;
                }
            }
            co_return ret;
        }
        else if(errno==EINTR){
        there:
            int repeat_times=g_repeat_times->getValue();
            while(repeat_times--){
                ret=::recvfrom(m_sockfd,buf,length,flag,(sockaddr*)from->getAddr(),&len);
                if(ret<0){
                    m_rd_err=errno;
                    if(errno==EINTR){
                        continue;
                    }
                }
                co_return ret;
            }
        }
    }
    co_return ret;
}

Task<int> Socket::recv_from(std::shared_ptr<Address> from,iovec* buf,size_t length,int flag){
    if(m_is_connected==false){
        m_rd_err=FDNOCONN;
        co_return -1;
    }
    msghdr msg{};
    msg.msg_iov=(iovec*)buf;
    msg.msg_iovlen=length;
    msg.msg_name=(void*)(from->getAddr());
    msg.msg_namelen=from->getAddrLen();
    int ret=::recvmsg(m_sockfd,&msg,flag);
    if(ret<0){
        m_rd_err=errno;
        if(errno==EAGAIN||errno==EWOULDBLOCK){
            co_await IOWaiter{m_sockfd,IOManager::READ};
            ret=::recvmsg(m_sockfd,&msg,flag);
            if(ret<0){
                m_rd_err=errno;
                if(errno==EINTR){
                    goto there;
                }
            }
            co_return ret;
        }
        else if(errno==EINTR){
        there:
            int repeat_times=g_repeat_times->getValue();
            while(repeat_times--){
                errno=0;
                ret=::recvmsg(m_sockfd,&msg,flag);
                if(ret<0){
                    m_rd_err=errno;
                    if(errno==EINTR){
                        continue;
                    }
                }
                co_return ret;
            }
        }
    }
    co_return ret;
}

std::shared_ptr<Address> Socket::remote_address(){
    if(m_remote_address){
        return m_remote_address;
    }

    std::shared_ptr<Address> ret;
    switch (m_family){
    case AF_INET:
        ret=std::make_shared<IPv4Address>();
        break;
    case AF_INET6:
        ret=std::make_shared<IPv6Address>();
        break;
    case AF_UNIX:
        ret=std::make_shared<UnixAddress>();
        break;
    default:
        ret=std::make_shared<UnknowAddress>(m_family);
        break;
    }

    socklen_t len=ret->getAddrLen();
    if(::getpeername(m_sockfd,(sockaddr*)ret->getAddr(),&len)){
        LOG_FMT_ERROR(g_logger,"getpeername error sockfd=%d errno=%d: %s",m_sockfd,errno,strerror(errno));
        return std::make_shared<UnknowAddress>(m_family);
    }
    if(m_family==AF_UNIX){
        std::dynamic_pointer_cast<UnixAddress>(ret)->setAddrLen(len);
    }
    m_remote_address=ret;
    return ret;
}

std::shared_ptr<Address> Socket::local_address(){
    if(m_local_address){
        return m_local_address;
    }

    std::shared_ptr<Address> ret;
    switch (m_family){
    case AF_INET:
        ret=std::make_shared<IPv4Address>();
        break;
    case AF_INET6:
        ret=std::make_shared<IPv6Address>();
        break;
    case AF_UNIX:
        ret=std::make_shared<UnixAddress>();
        break;
    default:
        ret=std::make_shared<UnknowAddress>(m_family);
        break;
    }

    socklen_t len=ret->getAddrLen();
    if(::getsockname(m_sockfd,(sockaddr*)ret->getAddr(),&len)){
        LOG_FMT_ERROR(g_logger,"getsockname error sockfd=%d errno=%d: %s",m_sockfd,errno,strerror(errno));
        return std::make_shared<UnknowAddress>(m_family);
    }
    if(m_family==AF_UNIX){
        std::dynamic_pointer_cast<UnixAddress>(ret)->setAddrLen(len);
    }
    m_local_address=ret;
    return ret;
}

int Socket::error(){
    int error=0;
    socklen_t len=sizeof(error);
    if(getsockopt(m_sockfd,SOL_SOCKET,SO_ERROR,&error,&len)){
        return -1;
    }
    return error;
}

std::ostream& Socket::dump(std::ostream& os) const{
    os<<"[sockfd="<<m_sockfd
        <<" is_connected="<<(m_is_connected ? "true":"false")
        <<" family="<<m_family
        <<" type="<<m_type
        <<" protocol="<<m_protocol;
    if(m_local_address){
        os<<" local_address="<<m_local_address->toString();
    }
    if(m_remote_address){
        os<<" remote_address="<<m_remote_address->toString();
    }
    os<<']';
    return os;
}

std::ostream& operator<<(std::ostream& os,const Socket& sock){
    return sock.dump(os);
}

bool Socket::cancel_read(){
    if(auto iom=IOManager::GetThis();iom){
        return iom->cancelEvent(m_sockfd,IOManager::READ);
    }
    return false;
}

bool Socket::cancel_write(){
    if(auto iom=IOManager::GetThis();iom){
        return iom->cancelEvent(m_sockfd,IOManager::WRITE);
    }
    return false;
}

bool Socket::cancel_accept(){
    if(auto iom=IOManager::GetThis();iom){
        return iom->cancelEvent(m_sockfd,IOManager::READ);
    }
    return false;
}

bool Socket::cancel_all(){
    if(auto iom=IOManager::GetThis();iom){
        return iom->cancelAll(m_sockfd);
    }
    return false;
}

} // namespace fox
