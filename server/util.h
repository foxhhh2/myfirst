#pragma once

#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

namespace fox{

inline bool fd_closed(int fd){
    int flag=fcntl(fd,F_GETFD);
    if(flag==-1&&errno==EBADF){
        return true;
    }
    return false;
}

inline void SetNonblock(int fd){
    if(fd<0){
        return;
    }
    int flag=fcntl(fd,F_GETFL);
    fcntl(fd,F_SETFL,flag|O_NONBLOCK);
}

inline void RmNonblock(int fd){
    if(fd<0){
        return;
    }
    int flag=fcntl(fd,F_GETFL);
    fcntl(fd,F_SETFL,flag&~O_NONBLOCK);
}

} // namespace fox
