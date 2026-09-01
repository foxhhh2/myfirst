#pragma once

#include <iostream>
#include <string_view>
#include <memory>
#include <string>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/un.h>

namespace fox{

class address{
public:
    virtual ~address()=default;

    int getFamily()const;

    virtual const sockaddr* getAddr()const=0;
    virtual socklen_t getAddrLen()const=0;
    virtual void insert(std::string& s)const=0;

    std::string toString();
    bool operator<(const address& rhs)const;
    bool operator==(const address& rhs)const;
    bool operator!=(const address& rhs)const;
};

class IPAddress:public address{
public:
    virtual std::shared_ptr<IPAddress> broadcastAddress(int prefix_len)=0;
    virtual std::shared_ptr<IPAddress> networkAddress(int prefix_len)=0;
    virtual std::shared_ptr<IPAddress> subnetMask(int prefix_len)=0;

    virtual uint16_t getPort()const=0;
    virtual void setPort(uint16_t port)=0;
};

class IPv4Address:public IPAddress{
public:
    IPv4Address()noexcept;
    IPv4Address(const sockaddr_in& addr)noexcept;
    IPv4Address(uint32_t addr=INADDR_ANY,uint16_t port=0)noexcept;
    IPv4Address(const std::string_view& addr="0.0.0.0",uint16_t port=0)noexcept;

    const sockaddr* getAddr()const override;
    socklen_t getAddrLen()const override;
    void insert(std::string& s)const override;

    std::shared_ptr<IPAddress> broadcastAddress(int prefix_len)override;
    std::shared_ptr<IPAddress> networkAddress(int prefix_len)override;
    std::shared_ptr<IPAddress> subnetMask(int prefix_len)override;
    uint16_t getPort()const override;
    void setPort(uint16_t port)override;

    static uint32_t Mask(int prefix);

private:
    sockaddr_in m_addr{};
};

class IPv6Address:public IPAddress{
public:
    IPv6Address()noexcept;
    IPv6Address(const sockaddr_in6& addr)noexcept;
    IPv6Address(const uint8_t* addr,uint16_t port=0)noexcept;
    IPv6Address(const std::string_view& addr="::",uint16_t port=0)noexcept;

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

private:
    sockaddr_in6 m_addr{};
};

class UnixAddress:public address{
public:
    UnixAddress();
    UnixAddress(const std::string_view& path);

    const sockaddr* getAddr()const override;
    socklen_t getAddrLen()const override;
    void insert(std::string& s)const override;

private:
    sockaddr_un m_addr{};
    socklen_t m_len=0;
};

class UnknowAddress:public address{
public:
    UnknowAddress(int family);

    const sockaddr* getAddr()const override;
    socklen_t getAddrLen()const override;
    void insert(std::string& s)const override;

private:
    sockaddr m_addr{};
};
    
} // namespace fox
