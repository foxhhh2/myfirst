#pragma once

#include <memory>
#include "server/bytearray.h"

namespace fox{

class Stream{
public:
    virtual ~Stream()=default;

    virtual int read(void* _buf,size_t length)=0;
    virtual int read(std::shared_ptr<ByteArray> ba,size_t length)=0;
    virtual int read_fixed(void* _buf,size_t length);
    virtual int read_fixed(std::shared_ptr<ByteArray> ba,size_t length);
    virtual int write(const void* _buf,size_t length)=0;
    virtual int write(std::shared_ptr<ByteArray> ba,size_t length)=0;
    virtual int write_fixed(const void* _buf,size_t length);
    virtual int write_fixed(std::shared_ptr<ByteArray> ba,size_t length);

    virtual void close()=0;
};
    
} // namespace fox
