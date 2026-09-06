#pragma once

#include <iostream>
#include <span>
#include <vector>
#include <map>
#include <string_view>
#include <memory>
#include <string>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/un.h>

namespace fox{

class Address{
public:
    virtual ~Address()=default;

    int getFamily()const;

    virtual const sockaddr* getAddr()const=0;
    virtual socklen_t getAddrLen()const=0;
    virtual void insert(std::string& s)const=0;

    std::string toString()const;
    friend std::ostream& operator<<(std::ostream& os,const Address& addr);
    bool operator<(const Address& rhs)const;
    bool operator==(const Address& rhs)const;
    bool operator!=(const Address& rhs)const;

    static bool GetDbAddress(std::vector<std::shared_ptr<Address>>& addrs,const std::string_view& host,int family=AF_UNSPEC,int type=0,int protocol=0);
    static std::shared_ptr<Address> GetDbAddress(std::string_view host,int family=AF_UNSPEC,int type=0,int protocol=0);
    static std::shared_ptr<class IPAddress> GetDbIPAddress(std::string_view host,int family=AF_UNSPEC,int type=0,int protocol=0);

    static bool GetInterFaceAddress(std::multimap<std::string,std::pair<std::shared_ptr<Address>,int>>& addrs,int family=AF_UNSPEC);
    static bool GetInterFaceAddress(std::vector<std::pair<std::shared_ptr<Address>,int>>& addrs,const std::string_view& iface,int family=AF_UNSPEC);

    static std::shared_ptr<Address> GetAddress(const sockaddr& addr);
};

class IPAddress:public Address{
public:
    virtual std::shared_ptr<IPAddress> broadcastAddress(int prefix_len)=0;
    virtual std::shared_ptr<IPAddress> networkAddress(int prefix_len)=0;
    virtual std::shared_ptr<IPAddress> subnetMask(int prefix_len)=0;

    virtual uint16_t getPort()const=0;
    virtual void setPort(uint16_t port)=0;

    //can not parse domain name
    static std::shared_ptr<IPAddress> GetAddress(uint16_t port,std::string_view addr,int type);
    // static int CountPrefix(uint32_t netmask);
    template<std::unsigned_integral T>
    static int CountPrefix(T netmask){
        int res=0;
        for(;netmask;res++){
            netmask&=netmask-1;
        }
        return res;
    }
    template<std::unsigned_integral T>
    static int CountPrefix(std::span<T> netmask){
        int n=netmask.size(),length=128/n;
        for(int i=0;i<n;i++){
            if(static_cast<T>(~netmask[i])){
                return i*length+CountPrefix<T>(netmask[i]);
            }
        }
        return 128;
    }
};

class IPv4Address:public IPAddress{
public:
    IPv4Address()noexcept;
    IPv4Address(uint16_t port)noexcept;
    IPv4Address(const sockaddr_in& addr)noexcept;
    IPv4Address(uint32_t addr,uint16_t port=0)noexcept;

    const sockaddr* getAddr()const override;
    socklen_t getAddrLen()const override;
    void insert(std::string& s)const override;

    std::shared_ptr<IPAddress> broadcastAddress(int prefix_len)override;
    std::shared_ptr<IPAddress> networkAddress(int prefix_len)override;
    std::shared_ptr<IPAddress> subnetMask(int prefix_len)override;
    uint16_t getPort()const override;
    void setPort(uint16_t port)override;

    static uint32_t Mask(int prefix);
    static std::shared_ptr<IPv4Address> GetAddress(uint16_t port=0,std::string_view addr="0.0.0.0")noexcept;

private:
    sockaddr_in m_addr{};
};

class IPv6Address:public IPAddress{
public:
    IPv6Address()noexcept;
    IPv6Address(uint16_t port)noexcept;
    IPv6Address(const sockaddr_in6& addr)noexcept;
    IPv6Address(const uint8_t addr[16],uint16_t port=0)noexcept;
    
    const sockaddr* getAddr()const override;
    socklen_t getAddrLen()const override;
    void insert(std::string& s)const override;

    std::shared_ptr<IPAddress> broadcastAddress(int prefix_len)override;
    std::shared_ptr<IPAddress> networkAddress(int prefix_len)override;
    std::shared_ptr<IPAddress> subnetMask(int prefix_len)override;
    uint16_t getPort()const override;
    void setPort(uint16_t port)override;

    static void ltob(const uint8_t* little,in6_addr* big);
    static void Mask(int prefix,uint8_t* ip);
    static std::shared_ptr<IPv6Address> GetAddress(uint16_t port=0,std::string_view addr="::")noexcept;

private:
    sockaddr_in6 m_addr{};
};

class UnixAddress:public Address{
public:
    UnixAddress();
    UnixAddress(std::string_view path);
    UnixAddress(const sockaddr_un& addr);

    const sockaddr* getAddr()const override;
    socklen_t getAddrLen()const override;
    void setAddrLen(socklen_t len){m_len=len;}
    void insert(std::string& s)const override;

    static std::shared_ptr<UnixAddress> GetAddress(std::string_view path);

private:
    sockaddr_un m_addr{};
    socklen_t m_len=0;
};

class UnknowAddress:public Address{
public:
    UnknowAddress(int family);
    UnknowAddress(const sockaddr& addr);

    const sockaddr* getAddr()const override;
    socklen_t getAddrLen()const override;
    void insert(std::string& s)const override;

private:
    sockaddr m_addr{};
};

std::ostream& operator<<(std::ostream& os,const Address& addr);
    
} // namespace fox
