#include "server/bytearray.h"

namespace fox{

ByteArray::~ByteArray(){
    mess* p=m_begin;
    while(p){
        m_end=p;
        p=p->ms_next;
        delete m_end;
    }
}

bool ByteArray::endian(int end){
    switch(end){
    case FOX_BIG_ENDIAN:
        m_endian=end;
        return true;
    case FOX_LITTLE_ENDIAN:
        m_endian=end;
        return true;
    default:
        return false;
    }
}

bool ByteArray::seek(long diff,SEEK sk){
    if((sk==sod&&diff>m_size)||(sk==eod&&(diff>0||-diff>m_size))){
        return false;
    }
    switch(sk){
    case cur:
        m_seek+=diff;
        break;
    case sod:
        m_seek=diff;
        break;
    case eod:
        m_seek=m_size+diff;
        break;
    defalut:
        return false;
    }
    size_t steps=m_seek/m_base_size;
    m_curr=m_begin;
    while(steps>0){
        m_curr=m_curr->ms_next;
    }
    return true;
}

void ByteArray::write(const void* _buf,size_t size){
    const char* buf=(const char*)_buf;
    size_t minsize,seek=m_seek%m_base_size;
    while(size>0){
        minsize=std::min(size,m_base_size-seek);
        memcpy(m_curr->ms_msg+seek,buf,minsize);
        if(seek+minsize>m_curr->ms_size){
            m_size+=seek+minsize-m_curr->ms_size;
            m_curr->ms_size=seek+minsize;
        }
        seek+=minsize;
        m_seek+=minsize;
        size-=minsize;
        buf+=minsize;
        if(seek==m_base_size){
            if(!m_curr->ms_next){
                m_curr->ms_next=new mess{new char[m_base_size]('\0')};
                m_end=m_curr->ms_next;
            }
            m_curr=m_curr->ms_next;
            seek=0;
        }
    }
}

void ByteArray::write(const std::vector<iovec>& buf,size_t size){
    for(auto& i:buf){
        write(i.iov_base,i.iov_len);
    }
}

void ByteArray::read(void* _buf,size_t size){
    m_gcount=0;
    char* buf=(char*)_buf;
    size_t seek=m_seek%m_base_size;
    while(size>0&&m_curr&&m_size!=m_seek){
        size_t minsize=std::min(m_curr->ms_size-seek,size);
        memcpy(buf,m_curr->ms_msg+seek,minsize);
        m_gcount+=minsize;
        m_seek+=minsize;
        seek+=minsize;
        buf+=minsize;
        size-=minsize;
        if(seek==m_base_size){
            seek=0;
            m_curr=m_curr->ms_next;
        }
    }
}

size_t ByteArray::read(std::vector<iovec>& buf,size_t len){
    size_t real_rd_size=std::min(len,m_size-m_seek);
    buf.resize(real_rd_size/m_base_size+1);
    len=real_rd_size;
    size_t index=0;
    while(len>0){
        size_t rd=len>m_base_size ? m_base_size:len;
        buf[index].iov_base=new char[rd];
        read(buf[index++].iov_base,rd);
        buf[index-1].iov_len=rd;
        len-=rd;
    }
    return real_rd_size;
}

void ByteArray::clear(){
    mess* p=m_begin->ms_next;
    while(p){
        m_curr=p;
        p=p->ms_next;
        delete m_curr;
    }
    m_end=m_begin;
    m_curr=m_begin;
    m_begin->ms_next=nullptr;
    memset(m_begin->ms_msg,0,m_begin->ms_size);
    m_begin->ms_size=0;
    m_seek=0;
    m_size=0;
    m_capacity=m_base_size;
}
    
} // namespace fox
