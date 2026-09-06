#include <sstream>
#include <span>
#include <cstring>
#include <string_view>
#include <format>
#include <netdb.h>
#include <ifaddrs.h>
#include "server/address.h"
#include "server/logdefine.h"

namespace fox{

static auto g_logger=LOGGER("system");

//==================== Address ================================
bool Address::GetDbAddress(std::vector<std::shared_ptr<Address>>& addrs,const std::string_view& host,int family,int type,int protocol){
    addrinfo hint,*req;
    memset(&hint,0,sizeof(addrinfo));
    hint.ai_family=family;
    hint.ai_socktype=type;
    hint.ai_protocol=protocol;

    std::string node;
    char* service=nullptr;
    //IPv6
    if(!host.empty()&&host[0]=='['){
        size_t pos=host.find_first_of(']');
        if(pos!=std::string_view::npos){
            node=host.substr(1,pos-1);
            if(host[pos+1]==':'){
                service=const_cast<char*>(host.data()+pos+2);
            }
        }
    }
    //node
    if(node.empty()){
        size_t pos=host.find_first_of(':');
        if(pos!=std::string_view::npos){
            service=const_cast<char*>(host.data()+pos+1);
            node=host.substr(0,pos);
        }
        else{
            node=host;
        }
    }

    int ret=getaddrinfo(node.c_str(),service,&hint,&req);
    if(ret){
        LOG_ERROR(g_logger)<<"address parse failed: "<<gai_strerror(ret);
        return false;
    }
    
    for(addrinfo* p=req;p;p=p->ai_next){
        addrs.push_back(GetAddress(*p->ai_addr));
    }
    freeaddrinfo(req);
    return true;
}

std::shared_ptr<Address> Address::GetDbAddress(std::string_view host,int family,int type,int protocol){
    std::vector<std::shared_ptr<Address>> addrs;
    if(GetDbAddress(addrs,host,family,type,protocol)){
        return addrs[0];
    }
    return nullptr;
}

std::shared_ptr<IPAddress> Address::GetDbIPAddress(std::string_view host,int family,int type,int protocol){
    std::vector<std::shared_ptr<Address>> addrs;
    if(GetDbAddress(addrs,host,family,type,protocol)){
        for(auto& i:addrs){
            std::shared_ptr<IPAddress> v=std::dynamic_pointer_cast<IPAddress>(i);
            if(v){
                return v;
            }
        }
    }
    return nullptr;
}

bool Address::GetInterFaceAddress(std::multimap<std::string,std::pair<std::shared_ptr<Address>,int>>& addrs,int family){
    ifaddrs* ifap;
    if(getifaddrs(&ifap)){
        LOG_ERROR(g_logger)<<"network interface parse fail: "<<strerror(errno);
        return false;
    }

    for(ifaddrs* p=ifap;p;p=p->ifa_next){
        if(family!=AF_UNSPEC&&family!=p->ifa_addr->sa_family){
            continue;
        }
        switch(p->ifa_addr->sa_family){
        case AF_INET:
            addrs.emplace(p->ifa_name,std::pair{std::make_shared<IPv4Address>(*(sockaddr_in*)p->ifa_addr),IPAddress::CountPrefix<uint32_t>(((sockaddr_in*)p->ifa_netmask)->sin_addr.s_addr)});
            break;
        case AF_INET6:
            addrs.emplace(p->ifa_name,std::pair{std::make_shared<IPv6Address>(*(sockaddr_in6*)p->ifa_addr),IPAddress::CountPrefix<uint8_t>(((sockaddr_in6*)p->ifa_netmask)->sin6_addr.__in6_u.__u6_addr8)});
            break;
        default:
            break;
        }
    }
    freeifaddrs(ifap);
    return !addrs.empty();
}

bool Address::GetInterFaceAddress(std::vector<std::pair<std::shared_ptr<Address>,int>>& addrs,const std::string_view& iface,int family){
    if(iface.empty()||iface=="*"){
        if(family==AF_INET||family==AF_UNSPEC){
            addrs.emplace_back(std::make_shared<IPv4Address>(),0);
        }
        if(family==AF_INET6||family==AF_UNSPEC){
            addrs.emplace_back(std::make_shared<IPv6Address>(),0);
        }
    }

    ifaddrs* ifap;
    if(getifaddrs(&ifap)){
        LOG_ERROR(g_logger)<<"network interface parse fail: "<<strerror(errno);
        return false;
    }

    for(ifaddrs* p=ifap;p;p=p->ifa_next){
        if((family!=AF_UNSPEC&&family!=p->ifa_addr->sa_family)||(p->ifa_name!=iface&&(!iface.empty()||iface!="*"))){
            continue;
        }
        switch(p->ifa_addr->sa_family){
        case AF_INET:
            addrs.emplace_back(std::make_shared<IPv4Address>(*(sockaddr_in*)p->ifa_addr),IPAddress::CountPrefix<uint32_t>(((sockaddr_in*)p->ifa_netmask)->sin_addr.s_addr));
            break;
        case AF_INET6:
            addrs.emplace_back(std::make_shared<IPv6Address>(*(sockaddr_in6*)p->ifa_addr),IPAddress::CountPrefix<uint8_t>(((sockaddr_in6*)p->ifa_netmask)->sin6_addr.__in6_u.__u6_addr8));
            break;
        default:
            break;
        }
    }
    freeifaddrs(ifap);
    return !addrs.empty();
}

std::shared_ptr<Address> Address::GetAddress(const sockaddr& addr){
    switch(addr.sa_family){
    case AF_INET:
        return std::make_shared<IPv4Address>(*(sockaddr_in*)&addr);
    case AF_INET6:
        return std::make_shared<IPv6Address>(*(sockaddr_in6*)&addr);
    case AF_UNIX:
        return std::make_shared<UnixAddress>(*(sockaddr_un*)&addr);
    default:
        return std::make_shared<UnknowAddress>(addr);
    }
}

int Address::getFamily()const{
    return getAddr()->sa_family;
}

std::string Address::toString()const{
    std::string s;
    insert(s);
    return s;
}

std::ostream& operator<<(std::ostream& os,const Address& addr){
    os<<addr.toString();
    return os;
}

bool Address::operator<(const Address& rhs)const{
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

bool Address::operator==(const Address& rhs)const{
    socklen_t minlen=std::min(getAddrLen(),rhs.getAddrLen());
    return getAddrLen()==rhs.getAddrLen()&&!memcmp(getAddr(),rhs.getAddr(),minlen);
}

bool Address::operator!=(const Address& rhs)const{
    socklen_t minlen=std::min(getAddrLen(),rhs.getAddrLen());
    return getAddrLen()!=rhs.getAddrLen()||memcmp(getAddr(),rhs.getAddr(),minlen);
}

//========================= IPAddress ==============================
std::shared_ptr<IPAddress> IPAddress::GetAddress(uint16_t port,std::string_view addr,int type){
    // struct addrinfo{
    //     int ai_flags;			/* Input flags.  */
    //     int ai_family;		/* Protocol family for socket.  */
    //     int ai_socktype;		/* Socket type.  */
    //     int ai_protocol;		/* Protocol for socket.  */
    //     socklen_t ai_addrlen;		/* Length of socket address.  */
    //     struct sockaddr *ai_addr;	/* Socket address for socket.  */
    //     char *ai_canonname;		/* Canonical name for service location.  */
    //     struct addrinfo *ai_next;	/* Pointer to next in list.  */
    // };

    addrinfo hint,*req;
    memset(&hint,0,sizeof(addrinfo));
    hint.ai_family=AF_UNSPEC;
    hint.ai_socktype=type;
    hint.ai_flags=AI_NUMERICHOST;

    int ret=getaddrinfo(addr.data(),nullptr,&hint,&req);
    if(ret){
        LOG_ERROR(g_logger)<<"address parse failed: "<<gai_strerror(ret);
        return nullptr;
    }
    auto ret_addr=std::dynamic_pointer_cast<IPAddress>(Address::GetAddress(*req->ai_addr));
    freeaddrinfo(req);
    return ret_addr;
}

// 二分
// int IPAddress::CountPrefix(uint32_t netmask){
//     int left=0,right=31;
//     while(left<=right){
//         int mid=(left+right)/2;
//         if((1u<<(31-mid))&netmask){
//             left=mid+1;
//         }
//         else{
//             right=mid-1;
//         }
//     }
//     return left;
// }

// int IPAddress::CountPrefix(uint8_t netmask[16]){
//     for(int i=0;i<16;i++){
//         if(netmask[i]<255){
//             return i*8+CountPrefix<uint8_t>(netmask[i]);
//         }
//     }
//     return 128;
// }

//========================= IPv4Address ===============================
uint32_t IPv4Address::Mask(int prefix){
    uint32_t res=0XFFFFFFFF<<(32-prefix);
    return res;
}

IPv4Address::IPv4Address()noexcept{
    m_addr.sin_family=AF_INET;
}

IPv4Address::IPv4Address(uint16_t port)noexcept{
    m_addr.sin_family=AF_INET;
    m_addr.sin_port=htons(port);
}

IPv4Address::IPv4Address(const sockaddr_in& addr)noexcept:m_addr(addr){}

IPv4Address::IPv4Address(uint32_t addr,uint16_t port)noexcept{
    m_addr.sin_family=AF_INET;
    m_addr.sin_port=htons(port);
    m_addr.sin_addr.s_addr=htonl(addr);
}

std::shared_ptr<IPv4Address> IPv4Address::GetAddress(uint16_t port,std::string_view addr)noexcept{
    sockaddr_in m_addr{};
    int ret=inet_pton(AF_INET,addr.data(),&m_addr.sin_addr.s_addr);
    if(ret==0){
        LOG_ERROR(g_logger)<<"IPv4 address invalid";
        return nullptr;
    }
    else if(ret==-1){
        LOG_ERROR(g_logger)<<"Not IPv4 address"<<" errono="<<errno<<": "<<strerror(errno);
        return nullptr;
    }
    m_addr.sin_family=AF_INET;
    m_addr.sin_port=htons(port);
    return std::make_shared<IPv4Address>(m_addr);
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

IPv6Address::IPv6Address(uint16_t port)noexcept{
    m_addr.sin6_family=AF_INET6;
    m_addr.sin6_port=htons(port);
}

IPv6Address::IPv6Address(const uint8_t addr[16],uint16_t port)noexcept{
    ltob(addr,&m_addr.sin6_addr);
    m_addr.sin6_family=AF_INET6;
    m_addr.sin6_port=htons(port);
}

std::shared_ptr<IPv6Address> IPv6Address::GetAddress(uint16_t port,std::string_view addr)noexcept{
    sockaddr_in6 m_addr{};
    int ret=inet_pton(AF_INET6,addr.data(),&m_addr.sin6_addr.__in6_u);
    if(ret==0){
        LOG_ERROR(g_logger)<<"IPv6 address invalid";
        return nullptr;
    }
    else if(ret==-1){
        LOG_ERROR(g_logger)<<"Not IPv6 address"<<" errono="<<errno<<": "<<strerror(errno);
        return nullptr;
    }
    m_addr.sin6_family=AF_INET6;
    m_addr.sin6_port=htons(port);
    return std::make_shared<IPv6Address>(m_addr);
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

std::shared_ptr<UnixAddress> UnixAddress::GetAddress(std::string_view path){
    return std::make_shared<UnixAddress>(path);
}

UnixAddress::UnixAddress(){
    m_addr.sun_family=AF_UNIX;
    m_len=offsetof(sockaddr_un,sun_path)+MAX_PATH_LEN;
}

UnixAddress::UnixAddress(std::string_view path){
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

UnixAddress::UnixAddress(const sockaddr_un& addr):m_addr(addr){}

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

UnknowAddress::UnknowAddress(const sockaddr& addr):m_addr(addr){}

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
