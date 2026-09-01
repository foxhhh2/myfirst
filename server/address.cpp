#include <sstream>
#include <cstring>
#include <string_view>
#include <format>
#include "address.h"
#include "logdefine.h"

namespace fox{

static auto g_logger=LOGGER("system");

//==================== address ================================
int address::getFamily()const{
    return getAddr()->sa_family;
}

std::string address::toString(){
    std::string s;
    insert(s);
    return s;
}

bool address::operator<(const address& rhs)const{
    socklen_t minlen=std::min(getAddrLen(),rhs.getAddrLen());
    int ret=memcmp(getAddr(),rhs.getAddr(),minlen);
    if(ret<0){
        return true;
    }
    else if(ret>0){
        return false;
    }
    else if(getAddrLen()<rhs.getAddrLen()){
        return true;
    }
    return false;
}

bool address::operator==(const address& rhs)const{
    socklen_t minlen=std::min(getAddrLen(),rhs.getAddrLen());
    return getAddrLen()==rhs.getAddrLen()&&!memcmp(getAddr(),rhs.getAddr(),minlen);
}

bool address::operator!=(const address& rhs)const{
    socklen_t minlen=std::min(getAddrLen(),rhs.getAddrLen());
    return getAddrLen()!=rhs.getAddrLen()||memcmp(getAddr(),rhs.getAddr(),minlen);
}

//========================= IPv4Address ===============================
uint32_t IPv4Address::Mask(int prefix){
    uint32_t res=0XFFFFFFFF<<(32-prefix);
    return res;
}

IPv4Address::IPv4Address()noexcept{
    m_addr.sin_family=AF_INET;
}

IPv4Address::IPv4Address(const sockaddr_in& addr)noexcept:m_addr(addr){}

IPv4Address::IPv4Address(uint32_t addr,uint16_t port)noexcept{
    m_addr.sin_family=AF_INET;
    m_addr.sin_port=htons(port);
    m_addr.sin_addr.s_addr=htonl(addr);
}

IPv4Address::IPv4Address(const std::string_view& addr,uint16_t port)noexcept{
    int ret=inet_pton(AF_INET,addr.data(),&m_addr.sin_addr.s_addr);
    if(ret==0){
        LOG_ERROR(g_logger)<<"IPv4 address invalid";
    }
    else if(ret==-1){
        LOG_ERROR(g_logger)<<"Not IPv4 address";
    }
    m_addr.sin_family=AF_INET;
    m_addr.sin_port=htons(port);
}

const sockaddr* IPv4Address::getAddr()const{
    return reinterpret_cast<const sockaddr*>(&m_addr);
}

socklen_t IPv4Address::getAddrLen()const{
    return sizeof(m_addr);
}

void IPv4Address::insert(std::string& s)const{
    uint32_t addr=ntohl(m_addr.sin_addr.s_addr);
    s=std::format("{}.{}.{}.{}:{}",(addr>>24)&0XFF,(addr>>16)&0XFF,(addr>>8)&0XFF,addr&0XFF,ntohs(m_addr.sin_port));
}

std::shared_ptr<IPAddress> IPv4Address::broadcastAddress(int prefix_len){
    if(prefix_len>30){
        return nullptr;
    }
    return std::make_shared<IPv4Address>(ntohl(m_addr.sin_addr.s_addr)&Mask(prefix_len)|(0XFFFFFFFF>>prefix_len),ntohs(m_addr.sin_port));
}

std::shared_ptr<IPAddress> IPv4Address::networkAddress(int prefix_len){
    if(prefix_len>30){
        return nullptr;
    }
    return std::make_shared<IPv4Address>(ntohl(m_addr.sin_addr.s_addr)&Mask(prefix_len),ntohs(m_addr.sin_port));
}

std::shared_ptr<IPAddress> IPv4Address::subnetMask(int prefix_len){
    if(prefix_len>30){
        return nullptr;
    }
    return std::make_shared<IPv4Address>(Mask(prefix_len),ntohs(m_addr.sin_port));
}

uint16_t IPv4Address::getPort()const{
    return ntohs(m_addr.sin_port);
}

void IPv4Address::setPort(uint16_t port){
    m_addr.sin_port=htons(port);
}

//======================= IPv6Address ============================
void IPv6Address::Mask(int prefix,uint8_t* ip){
    int byte=15-prefix/8;
    int bits=prefix%8;
    for(int i=0;i<16;i++){
        if(i<byte){
            ip[i]=0X00;
        }
        else if(i==byte){
            ip[i]=0XFF<<bits;
        }
        else{
            ip[i]=0XFF;
        }
    }
}

void IPv6Address::ltob(const uint8_t* little,in6_addr* big){
    for(int i=0;i<16;i++){
        big->__in6_u.__u6_addr8[i]=little[15-i];
    }
}

IPv6Address::IPv6Address(const sockaddr_in6& addr)noexcept:m_addr(addr){}

IPv6Address::IPv6Address()noexcept{
    m_addr.sin6_family=AF_INET6;
}

IPv6Address::IPv6Address(const uint8_t* addr,uint16_t port)noexcept{
    ltob(addr,&m_addr.sin6_addr);
    m_addr.sin6_family=AF_INET6;
    m_addr.sin6_port=htons(port);
}

IPv6Address::IPv6Address(const std::string_view& addr,uint16_t port)noexcept{
    int ret=inet_pton(AF_INET6,addr.data(),&m_addr.sin6_addr.__in6_u);
    if(ret==0){
        LOG_ERROR(g_logger)<<"IPv6 address invalid";
    }
    else if(ret==-1){
        LOG_ERROR(g_logger)<<"Not IPv6 address";
    }
    m_addr.sin6_family=AF_INET6;
    m_addr.sin6_port=htons(port);
}

const sockaddr* IPv6Address::getAddr()const{
    return reinterpret_cast<const sockaddr*>(&m_addr);
}

socklen_t IPv6Address::getAddrLen()const{
    return sizeof(m_addr);
}

void IPv6Address::insert(std::string& s)const{
    char ip[46]={0};
    inet_ntop(AF_INET6,&m_addr.sin6_addr,ip,46);
    s=std::format("[{}]:{}",ip,ntohs(m_addr.sin6_port));
}

std::shared_ptr<IPAddress> IPv6Address::broadcastAddress(int prefix_len){
    if(prefix_len>126){
        return nullptr;
    }

    sockaddr_in6 addr(m_addr);
    int byte=prefix_len/8;
    int bits=prefix_len%8;
    for(int i=byte;i<16;i++){
        if(i==byte){
            addr.sin6_addr.__in6_u.__u6_addr8[i]|=0XFF>>bits;
        }
        else{
            addr.sin6_addr.__in6_u.__u6_addr8[i]=0XFF;
        }
    }
    return std::make_shared<IPv6Address>(addr);
}

std::shared_ptr<IPAddress> IPv6Address::networkAddress(int prefix_len){
    if(prefix_len>126){
        return nullptr;
    }

    sockaddr_in6 addr(m_addr);
    int byte=prefix_len/8;
    int bits=prefix_len%8;
    for(int i=byte;i<16;i++){
        if(i==byte){
            addr.sin6_addr.__in6_u.__u6_addr8[i]&=0XFF<<(8-bits);
        }
        else{
            addr.sin6_addr.__in6_u.__u6_addr8[i]=0X00;
        }
    }
    return std::make_shared<IPv6Address>(addr);
}

std::shared_ptr<IPAddress> IPv6Address::subnetMask(int prefix_len){
    if(prefix_len>126){
        return nullptr;
    }

    uint8_t ip[16];
    Mask(prefix_len,ip);
    return std::make_shared<IPv6Address>(ip,ntohs(m_addr.sin6_port));
}

uint16_t IPv6Address::getPort()const{
    return ntohs(m_addr.sin6_port);
}

void IPv6Address::setPort(uint16_t port){
    m_addr.sin6_port=htons(port);
}

//============================ UnixAddress ============================
static const size_t MAX_PATH_LEN=sizeof(((sockaddr_un*)0)->sun_path)-1;

UnixAddress::UnixAddress(){
    m_addr.sun_family=AF_UNIX;
    m_len=offsetof(sockaddr_un,sun_path)+MAX_PATH_LEN;
}

UnixAddress::UnixAddress(const std::string_view& path){
    m_addr.sun_family=AF_UNIX;
    m_len=offsetof(sockaddr_un,sun_path)+path.size()+1;

    if((!path.empty()&&path[0]=='\0')||path.empty()){
        m_len--;
    }
    if(path.size()>=sizeof(m_addr.sun_path)){
        throw std::logic_error("path too long");
    }
    memcpy(&m_addr.sun_path,path.data(),path.size());
}

const sockaddr* UnixAddress::getAddr()const{
    return reinterpret_cast<const sockaddr*>(&m_addr);
}

socklen_t UnixAddress::getAddrLen()const{
    return m_len;
}

void UnixAddress::insert(std::string& s)const{
    const char* pos=m_addr.sun_path;
    if(m_len>offsetof(sockaddr_un,sun_path)&&m_addr.sun_path[0]=='\0'){
        s='\0';
        pos++;
    }
    s+=pos;
}

//=========================== UnknowAddress =============================
UnknowAddress::UnknowAddress(int family){
    m_addr.sa_family=family;
}

const sockaddr* UnknowAddress::getAddr()const{
    return &m_addr;
}

socklen_t UnknowAddress::getAddrLen()const{
    return sizeof(m_addr);
}

void UnknowAddress::insert(std::string& s)const{
    s=std::format("[UnknowAddress family: {}]",m_addr.sa_family);
}
    
} // namespace fox
