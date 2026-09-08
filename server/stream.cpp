#include "server/stream.h"

namespace fox{

int Stream::read_fixed(void* _buf,size_t length){
    size_t ret=length;
    char* buf=(char*)_buf;
    while(length>0){
        int rd_size=read(buf,length);
        if(rd_size<=0){
            return rd_size;
        }
        buf+=rd_size;
        length-=rd_size;
    }
    return ret;
}

int Stream::read_fixed(std::shared_ptr<ByteArray> ba,size_t length){
    size_t ret=length;
    while(length>0){
        int rd_size=read(ba,length);
        if(rd_size<=0){
            return rd_size;
        }
        length-=rd_size;
    }
    return ret;
}

int Stream::write_fixed(const void* _buf,size_t length){
    size_t ret=length;
    char* buf=(char*)_buf;
    while(length>0){
        int wr_size=write(buf,length);
        if(wr_size<=0){
            return wr_size;
        }
        buf+=wr_size;
        length-=wr_size;
    }
    return ret;
}

int Stream::write_fixed(std::shared_ptr<ByteArray> ba,size_t length){
    size_t ret=length;
    while(length>0){
        int wr_size=write(ba,length);
        if(wr_size<=0){
            return wr_size;
        }
        length-=wr_size;
    }
    return ret;
}
    
} // namespace fox
