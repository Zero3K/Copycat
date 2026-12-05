#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#ifdef _WIN32
#include "win32_ansi.hpp"
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <poll.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <chrono>
#endif
namespace copycat::socket_platform {
#ifdef _WIN32
using Socket=SOCKET;
using Length=int;
inline constexpr Socket invalid=INVALID_SOCKET;
inline bool nonblocking(Socket s){u_long mode=1;return ioctlsocket(s,FIONBIO,&mode)==0;}
inline bool would_block(){return WSAGetLastError()==WSAEWOULDBLOCK;}
inline bool connect_pending(){return would_block();}
inline void close(Socket s){closesocket(s);}
inline bool exclusive(Socket s){BOOL value=TRUE;return setsockopt(s,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,reinterpret_cast<const char*>(&value),sizeof(value))==0;}
inline int send_bytes(Socket s,const char* data,int count){return send(s,data,count,0);}
inline bool finish(Socket s){return shutdown(s,SD_SEND)==0;}
inline std::uint32_t ticks(){return GetTickCount();}
#else
using Socket=int;
using Length=socklen_t;
inline constexpr Socket invalid=-1;
inline bool nonblocking(Socket s){const int flags=fcntl(s,F_GETFL,0);return flags!=-1&&fcntl(s,F_SETFL,flags|O_NONBLOCK)!=-1;}
inline bool would_block(){return errno==EWOULDBLOCK||errno==EAGAIN||errno==EINTR;}
inline bool connect_pending(){return errno==EINPROGRESS||would_block();}
inline void close(Socket s){::close(s);}
// POSIX default bind semantics, without SO_REUSEADDR.
inline bool exclusive(Socket){return true;}
inline int send_bytes(Socket s,const char* data,int count){return static_cast<int>(send(s,data,count,MSG_NOSIGNAL));}
inline bool finish(Socket s){return shutdown(s,SHUT_WR)==0;}
inline std::uint32_t ticks(){return static_cast<std::uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());}
#endif
inline std::optional<std::string> resolve_ipv4(std::string_view address) {
    in_addr numeric{};
    std::string input(address);
    if (inet_pton(AF_INET,input.c_str(),&numeric)==1) {
        char text[INET_ADDRSTRLEN]{};
        if (inet_ntop(AF_INET,&numeric,text,sizeof(text))) return std::string(text);
        return {};
    }
    if (!input.empty()&&input.find_first_not_of("0123456789.")==std::string::npos)return {};
    addrinfo hints{};hints.ai_family=AF_INET;hints.ai_socktype=SOCK_STREAM;
    addrinfo* result=nullptr;
    if (getaddrinfo(input.c_str(),nullptr,&hints,&result)!=0)return {};
    std::optional<std::string> resolved;
    for (auto* entry=result;entry;entry=entry->ai_next) {
        const auto* peer=reinterpret_cast<const sockaddr_in*>(entry->ai_addr);
        char text[INET_ADDRSTRLEN]{};
        if (inet_ntop(AF_INET,&peer->sin_addr,text,sizeof(text))) {
            resolved=std::string(text);break;
        }
    }
    freeaddrinfo(result);
    return resolved;
}
struct Ready {bool failed=false,read=false,write=false,error=false;};
inline Ready readiness(Socket s,bool want_read,bool want_write){
#ifdef _WIN32
    // One socket per set, avoiding the Windows FD_SETSIZE capacity limit.
    fd_set reads,writes,errors;FD_ZERO(&reads);FD_ZERO(&writes);FD_ZERO(&errors);
    if(want_read)FD_SET(s,&reads);
    if(want_write)FD_SET(s,&writes);
    FD_SET(s,&errors);timeval timeout{};
    if(select(0,&reads,&writes,&errors,&timeout)==SOCKET_ERROR)return {true};
    return {false,FD_ISSET(s,&reads)!=0,FD_ISSET(s,&writes)!=0,FD_ISSET(s,&errors)!=0};
#else
    // poll avoids the POSIX select() descriptor-number limit.
    pollfd p{s,static_cast<short>((want_read?POLLIN:0)|(want_write?POLLOUT:0)),0};
    const int result=poll(&p,1,0);
    if(result<0)return {errno!=EINTR};
    return {false,(p.revents&(POLLIN|POLLHUP))!=0,(p.revents&POLLOUT)!=0,(p.revents&(POLLERR|POLLNVAL))!=0};
#endif
}
inline bool socket_ok(Socket s){int error=0;Length length=sizeof(error);return getsockopt(s,SOL_SOCKET,SO_ERROR,reinterpret_cast<char*>(&error),&length)==0&&error==0;}
inline void abort(Socket s){linger option{1,0};setsockopt(s,SOL_SOCKET,SO_LINGER,reinterpret_cast<const char*>(&option),sizeof(option));}
}
