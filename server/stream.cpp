#include "server/stream.h"

namespace fox{

Task<int> Stream::read_fixed(void* _buf,size_t length){
    size_t ret=length;
    char* buf=(char*)_buf;
    while(length>0){
        int rd_size=co_await read(buf,length);
        if(rd_size<=0){
            co_return rd_size;
        }
        buf+=rd_size;
        length-=rd_size;
    }
    co_return ret;
}

Task<int> Stream::read_fixed(std::shared_ptr<ByteArray> ba,size_t length){
    size_t ret=length;
    while(length>0){
        int rd_size=co_await read(ba,length);
        if(rd_size<=0){
            co_return rd_size;
        }
        length-=rd_size;
    }
    co_return ret;
}

Task<int> Stream::write_fixed(const void* _buf,size_t length){
    size_t ret=length;
    char* buf=(char*)_buf;
    while(length>0){
        int wr_size=co_await write(buf,length);
        if(wr_size<=0){
            co_return wr_size;
        }
        buf+=wr_size;
        length-=wr_size;
    }
    co_return ret;
}

Task<int> Stream::write_fixed(std::shared_ptr<ByteArray> ba,size_t length){
    size_t ret=length;
    while(length>0){
        int wr_size=co_await write(ba,length);
        if(wr_size<=0){
            co_return wr_size;
        }
        length-=wr_size;
    }
    co_return ret;
}
    
} // namespace fox
