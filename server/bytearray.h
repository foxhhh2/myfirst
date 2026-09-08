#pragma once

#include <vector>
#include <string>
#include <string_view>
#include <memory>
#include <cstring>
#include <type_traits>
#include <sys/socket.h>
#include "server/macro.h"

namespace fox{

static std::shared_ptr<Logger> g_logger=LOGGER("system");

class ByteArray{
public:
    struct mess{
        ~mess(){
            if(ms_msg){
                delete[] ms_msg;
            }
        }

        char* ms_msg=nullptr;
        mess* ms_next=nullptr;
        size_t ms_size=0;
    };

    enum SEEK{
        sod,
        cur,
        eod,
    };

    ByteArray(size_t base_size=4096):m_base_size(base_size),m_capacity(base_size),m_begin(new mess{new char[m_base_size]('\0')}),m_end(m_begin),m_curr(m_begin){}
    ~ByteArray();

    size_t size(){return m_size;}
    size_t capacity(){return m_capacity;}
    bool endian(){return m_endian;}
    bool endian(int end);
    bool is_eod(){return m_seek==m_size;}
    size_t seek(){return m_seek;}
    size_t gcount(){return m_gcount;}
    bool seek(long diff,SEEK sk=sod);

    const iovec* rdbuf(SEEK sk=sod);
    iovec* wrbuf(SEEK sk=sod);
    int get_buf(std::vector<iovec>& iovs,size_t length,SEEK sk=sod);

    void write(const void* buf,size_t size);
    void write(const std::vector<iovec>& buf,size_t size);
    void read(void* buf,size_t size);
    void read(std::vector<iovec>& buf,size_t len);
    template<size_t size=0>
    bool to_file(std::string_view file,bool is_bin=true){
        std::ofstream of;
        if(is_bin){
            of.open(file.data(),std::ios::out|std::ios::trunc|std::ios::binary);
        }
        else{
            of.open(file.data(),std::ios::out|std::ios::trunc);
        }
        if(!of){
            LOG_FMT_ERROR(g_logger,"ByteArray::to_file: write to file: %s failed errno=%d: %s",file.data(),errno,strerror(errno));
            return false;
        }
        return to_file<size>(of);
    }
    template<size_t size=0>
    bool to_file(std::ofstream& of){
        if(!of){
            LOG_FMT_ERROR(g_logger,"ByteArray::to_file: write to file failed errno=%d: %s",errno,strerror(errno));
            return false;
        }
        if(!seek(0)){
            return false;
        }
        while(m_seek!=m_size){
            std::string buf=read<size>();
            of.write(buf.c_str(),buf.size());
        }
        return true;
    }
    template<size_t size=0>
    bool from_file(std::string_view file,bool is_bin=true){
        std::ifstream ifs;
        if(is_bin){
            ifs.open(file.data(),std::ios::in|std::ios::binary);
        }
        else{
            ifs.open(file.data(),std::ios::in);
        }
        if(!ifs){
            LOG_FMT_ERROR(g_logger,"ByteArray::from_file: write to file: %s failed errno=%d: %s",file.data(),errno,strerror(errno));
            return false;
        }
        return from_file<size>(ifs);
    }
    template<size_t size=0>
    bool from_file(std::ifstream& ifs){
        if(!ifs){
            LOG_FMT_ERROR(g_logger,"ByteArray::from_file: write to file failed errno=%d: %s",errno,strerror(errno));
            return false;
        }
        if(!seek(0)){
            return false;
        }
        std::string buf(m_base_size,'\0');
        while(ifs){
            ifs.read(buf.data(),buf.size());
            std::streamsize rd=ifs.gcount();
            if(rd>0){
                write<size>(std::string_view(buf.data(),rd));
            }
        }
        return true;
    }
    void clear();

    template<std::unsigned_integral T>
    void write(T value){
        if constexpr(sizeof(T)<4){
            write_fixed(value);
        }
        else{
            uint8_t temp[sizeof(T)+1];
            int8_t i=0;
            while(value>=0x80){
                temp[i++]=(value&0x7f)|0x80;
                value>>=7;
            }
            temp[i++]=value;
            write(temp,i);
        }
    }

    template<std::integral T>
    void write_fixed(T value){
        if(m_endian!=FOX_BYTE_ORDER){
            value=byteswap(value);
        }
        write(&value,sizeof(T));
    }

    template<std::signed_integral T>
    void write(T value){
        using U=std::make_unsigned_t<T>;
        U v=value<0 ? (static_cast<U>(-(value+1))*2+1) : (static_cast<U>(value)*2);
        write(v);
    }

    template<std::floating_point T>
    void write(T value){
        using un_type=std::conditional_t<sizeof(T)==4,uint32_t,uint64_t>;
        un_type temp=0;
        memcpy(&temp,&value,sizeof(T));
        write_fixed(temp);
    }

    //size=8|16|32|64 other without length
    template<size_t size=0>
    void write(std::string_view value){
        if constexpr(size==8){
            uint8_t si=value.size();
            write(&si,1);
        }
        else if constexpr(size==16){
            write_fixed<uint16_t>(value.size());
        }
        else if constexpr(size==32){
            write_fixed<uint32_t>(value.size());
        }
        else if constexpr(size==64){
            write_fixed<uint64_t>(value.size());
        }
        write(value.data(),value.size());
    }

    template<std::unsigned_integral T>
    T read(){
        if constexpr(sizeof(T)<4){
            return read_fixed<T>();
        }
        else{
            T value=0;
            constexpr int n=sizeof(T)*8;
            for(int i=0;i<n;i+=7){
                uint8_t c=read_fixed<uint8_t>();
                if(c<0x80){
                    value|=static_cast<T>(c)<<i;
                    break;
                }
                value|=static_cast<T>(c&0x7f)<<i;
            }
            return value;
        }
    }

    template<std::signed_integral T>
    T read(){
        using U=std::make_unsigned_t<T>;
        U value=read<U>();
        if(value&1){
            return -static_cast<T>((value+1)/2);
        }
        return static_cast<T>(value/2);
    }

    template<std::floating_point T>
    T read(){
        T value;
        using un_type=std::conditional_t<sizeof(T)==4,uint32_t,uint64_t>;
        un_type temp=read_fixed<un_type>();
        memcpy(&value,&temp,sizeof(T));
        return value;
    }

    template<std::integral T>
    T read_fixed(){
        T value=0;
        read(&value,sizeof(T));
        if(m_endian!=FOX_BYTE_ORDER){
            value=byteswap(value);
        }
        return value;
    }

    //size=8|16|32|64 other without length
    template<size_t size=0>
    std::string read(){
        std::string s;
        if constexpr(size==8){
            uint8_t len;
            read(&len,1);
            s.resize(len);
        }
        else if constexpr(size==16){
            s.resize(read_fixed<uint16_t>());
        }
        else if constexpr(size==32){
            s.resize(read_fixed<uint32_t>());
        }
        else if constexpr(size==64){
            s.resize(read_fixed<uint64_t>());
        }
        else{
            s.resize(m_size-m_seek);
        }
        read(s.data(),s.size());
        return s;
    }

    template<std::integral T>
    static T byteswap(T value){
        if constexpr(std::is_same_v<T,uint16_t>){
            return __builtin_bswap16(value);
        }
        else if constexpr(std::is_same_v<T,uint32_t>){
            return __builtin_bswap32(value);
        }
        else if constexpr(std::is_same_v<T,uint64_t>){
            return __builtin_bswap64(value);
        }
        return value;
    }

private:
    size_t m_base_size=0;
    size_t m_capacity=0;
    size_t m_size=0;
    size_t m_seek=0;
    size_t m_gcount=0;
    int m_endian=FOX_BYTE_ORDER;
    mess* m_begin=nullptr;
    mess* m_end=nullptr;
    mess* m_curr=nullptr;
};

} // namespace fox
