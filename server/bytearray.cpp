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
    default:
        return false;
    }
    size_t steps=m_seek/m_base_size;
    m_curr=m_begin;
    while(steps>0){
        m_curr=m_curr->ms_next;
        steps--;
    }
    return true;
}

const iovec* ByteArray::rdbuf(SEEK sk){
    iovec* iov=new iovec;
    switch (sk){
    case sod:
        iov->iov_base=m_begin->ms_msg;
        iov->iov_len=m_begin->ms_size;
        break;
    case cur:{
        size_t remain=m_seek%m_base_size;
        iov->iov_base=m_curr->ms_msg+remain;
        iov->iov_len=m_curr->ms_size-remain;
        break;
    }
    default:
        return nullptr;
    }
    return iov;
}

iovec* ByteArray::wrbuf(SEEK sk){
    iovec* iov=new iovec;
    switch (sk){
    case sod:
        iov->iov_base=m_begin->ms_msg;
        iov->iov_len=m_begin->ms_size;
        break;
    case cur:{
        size_t cur_remain=m_seek%m_base_size;
        iov->iov_base=m_curr->ms_msg+cur_remain;
        iov->iov_len=m_curr->ms_size-cur_remain;
        break;
    }
    default:
        return nullptr;
    }

    // if(remain<=length){
    //     long diff=length-remain;
    //     while(diff>=0){
    //         size_t cur_remain=m_base_size-m_size%m_base_size;
    //         diff-=cur_remain;
    //         if(cur_remain==m_base_size&&diff>=0){
    //             m_end->ms_next=new mess{new char[m_base_size]('\0')};
    //             m_end=m_end->ms_next;
    //         }
    //     }
    // }
    return iov;
}

int ByteArray::get_buf(std::vector<iovec>& iovs,size_t length,SEEK sk){
    if(sk==sod){
        mess* p=m_begin;
        size_t require=std::min(length,m_size);
        size_t iov_num=require/m_base_size;
        for(size_t i=0;i<iov_num;i++){
            iovs.emplace_back(iovec{p->ms_msg,m_base_size});
            p=p->ms_next;
        }
        if(require%m_base_size){
            iovs.emplace_back(iovec{p->ms_msg,require%m_base_size});
        }
        return require;
    }
    else if(sk==cur){
        size_t require;
        if(length>m_size-m_seek){
            length=m_size-m_seek;
            require=length;
        }
        if(m_curr==m_end){
            iovs.emplace_back(iovec{m_curr->ms_msg+m_seek%m_base_size,length});
            return length;
        }
        else{
            size_t cur_remain=m_curr->ms_size-(m_seek%m_base_size);
            iovs.emplace_back(iovec{m_curr->ms_msg+m_seek%m_base_size,cur_remain});
            length-=cur_remain;
        }
        mess* p=m_curr->ms_next;
        size_t iov_num=length/m_base_size;
        for(size_t i=0;i<iov_num;i++){
            iovs.emplace_back(iovec{p->ms_msg,m_base_size});
            p=p->ms_next;
        }
        if(length%m_base_size){
            iovs.emplace_back(iovec{p->ms_msg,length%m_base_size});
        }
        return require;
    }
    else{
        return 0;
    }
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

void ByteArray::read(std::vector<iovec>& buf,size_t len){
    len=std::min(len,m_size-m_seek);
    size_t total=0;
    buf.clear();
    while(total<len){
        size_t rd=std::min(len-total,m_base_size);
        iovec iov;
        iov.iov_base=new char[rd]; // caller owns this buffer
        read(iov.iov_base,rd);
        iov.iov_len=m_gcount;
        buf.push_back(iov);
        total+=m_gcount;
        if(m_gcount==0){
            break;
        }
    }
    m_gcount=total;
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
