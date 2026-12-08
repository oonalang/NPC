#pragma once
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <limits>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <unistd.h>

namespace managed_read {
using Address=std::uintptr_t;
struct CopyChannel {
    int descriptors[2]{-1,-1};
    void Reset() noexcept {
        for(auto& descriptor:descriptors) {if(descriptor>=0) close(descriptor);descriptor=-1;}
    }
    ~CopyChannel() {Reset();}
    bool Copy(Address source,void* destination,std::size_t size) noexcept {
        if(size>4096) return false;
        if(descriptors[0]<0 && pipe2(descriptors,O_CLOEXEC|O_NONBLOCK)!=0) return false;
        ssize_t sent;
        do {sent=syscall(SYS_write,descriptors[1],reinterpret_cast<void*>(source),size);} while(sent<0 && errno==EINTR);
        if(sent!=static_cast<ssize_t>(size)) {Reset();return false;}
        ssize_t received;
        do {received=syscall(SYS_read,descriptors[0],destination,size);} while(received<0 && errno==EINTR);
        if(received!=static_cast<ssize_t>(size)) {Reset();return false;}
        return true;
    }
};
inline bool Copy(Address source,void* destination,std::size_t size) noexcept {
    if(!source || !destination || !size || size>static_cast<std::size_t>(std::numeric_limits<ssize_t>::max()) ||
        size-1>std::numeric_limits<Address>::max()-source) return false;
    thread_local bool useChannel=false;
    if(!useChannel) {
        iovec local{destination,size},remote{reinterpret_cast<void*>(source),size};
        ssize_t copied;
        do {copied=syscall(SYS_process_vm_readv,getpid(),&local,1UL,&remote,1UL,0UL);} while(copied<0 && errno==EINTR);
        if(copied==static_cast<ssize_t>(size)) return true;
        if(copied>=0 || (errno!=ENOSYS && errno!=EPERM && errno!=EACCES)) return false;
        useChannel=true;
    }
    thread_local CopyChannel channel;
    return channel.Copy(source,destination,size);
}
template<class T> inline bool Read(Address object,std::size_t offset,T& value) noexcept {
    value={};
    if(!object || offset>std::numeric_limits<Address>::max()-object) return false;
    T copy{};
    if(!Copy(object+offset,&copy,sizeof(copy))) return false;
    value=copy;return true;
}
}
