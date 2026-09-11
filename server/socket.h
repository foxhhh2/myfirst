#pragma once

#include <memory>
#include <cstring>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include "server/address.h"
#include "server/iomanager.h"

namespace fox{

class Socket:public std::enable_shared_from_this<Socket>{
public:
    Socket(const Socket& other)=delete;
    Socket& operator=(const Socket& other)=delete;

    Socket(int family,int type,int protocol=0);
    ~Socket();

    int64_t get_send_timeout();
    bool set_send_timeout(int64_t send_timeout);
    int64_t get_recv_timeout();
    bool set_recv_timeout(int64_t send_timeout);
    bool get_option(int level,int option,void* res,size_t& len);
    template<typename T>
    bool get_option(int level,int option,T& res){
        size_t length=sizeof(T);
        return get_option(level,option,&res,length);
    }
    bool set_option(int level,int option,const void* res,size_t len);
    template<typename T>
    bool set_option(int level,int option,const T& res){
        size_t length=sizeof(T);
        return set_option(level,option,&res,length);
    }

    Task<std::shared_ptr<Socket>> accept();
    bool bind(const std::shared_ptr<Address> addr);
    Task<bool> connect(const std::shared_ptr<Address> addr);
    bool listen(int backlog=SOMAXCONN);
    bool close();
    
    Task<int> send(const void* buf,size_t length,int flag=0);
    Task<int> send(const iovec* buf,size_t length,int flag=0);
    Task<int> send_to(const std::shared_ptr<Address> to,const void* buf,size_t length,int flag=0);
    Task<int> send_to(const std::shared_ptr<Address> to,const iovec* buf,size_t length,int flag=0);
    
    Task<int> recv(void* buf,size_t length,int flag=0);
    Task<int> recv(iovec* buf,size_t length,int flag=0);
    Task<int> recv_from(std::shared_ptr<Address> from,char* buf,size_t length,int flag=0);
    Task<int> recv_from(std::shared_ptr<Address> from,iovec* buf,size_t length,int flag=0);

    std::shared_ptr<Address> remote_address();
    std::shared_ptr<Address> local_address();
    int family()const{return m_family;}
    int type()const{return m_type;}
    int protocol()const{return m_protocol;}
    int socket_fd()const{return m_sockfd;}
    int error();
    std::ostream& dump(std::ostream& os) const;
    friend std::ostream& operator<<(std::ostream& os,const Socket& sock);

    bool is_connected()const{return m_is_connected;}
    bool is_valid()const{return m_sockfd>=0;}

    bool cancel_read();
    bool cancel_write();
    bool cancel_accept();
    bool cancel_all();

    static std::shared_ptr<Socket> GetTCP(int family);
    static std::shared_ptr<Socket> GetUDP(int family);

    static thread_local int m_rd_err;
    static thread_local int m_wr_err;
    static thread_local int m_con_err;
    static thread_local int m_acc_err;

private:
    void init_sock();
    bool new_sock();
    bool init(int sockfd);

    int m_sockfd=-1;
    int m_family;
    int m_type;
    int m_protocol;
    bool m_is_connected=false;

    std::shared_ptr<Address> m_local_address;
    std::shared_ptr<Address> m_remote_address;
};
inline thread_local int Socket::m_rd_err=0;
inline thread_local int Socket::m_wr_err=0;
inline thread_local int Socket::m_con_err=0;
inline thread_local int Socket::m_acc_err=0;
std::ostream& operator<<(std::ostream& os,const Socket& sock);

enum{
    IPv4=AF_INET,
    IPv6=AF_INET6,
    UNIX=AF_UNIX
};

enum{
    TCP=SOCK_STREAM,
    UDP=SOCK_DGRAM,
};

enum{
    FDNOCONN=150
};
   
} // namespace fox
