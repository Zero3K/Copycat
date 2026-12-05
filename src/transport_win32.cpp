#include "transport_win32.hpp"
#include "transport_policy.hpp"
namespace copycat::win32 {
namespace sp=socket_platform;
void Transport::close_conn(Socket s,bool graceful){
    auto it=connections.find(s);if(it==connections.end())return;
    if(!graceful){
        // A cancelled partial send must not deliberately signal a clean EOF.
        sp::abort(s);
    }
    sp::close(s);connections.erase(it);
}
void Transport::stop(){if(listener!=sp::invalid){sp::close(listener);listener=sp::invalid;}while(!connections.empty())close_conn(connections.begin()->first);}
bool Transport::busy() const {for(const auto& e:connections)if(e.second.outgoing)return true;return false;}
bool Transport::full() const {return transport_policy::full(connections.size());}
bool Transport::start(unsigned short local_port,std::uint32_t bind_address){
    stop();listener=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if(listener==sp::invalid)return false;
    sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(local_port);a.sin_addr.s_addr=htonl(bind_address);
    // Do not allow a second process to bind to the same local TCP port.
    if(!sp::exclusive(listener)||
       !sp::nonblocking(listener)||bind(listener,reinterpret_cast<sockaddr*>(&a),sizeof(a))||listen(listener,SOMAXCONN)){
        stop();return false;
    }
    return true;
}
unsigned short Transport::bound_port() const {
    sockaddr_in a{};sp::Length length=sizeof(a);
    return listener!=sp::invalid&&getsockname(listener,reinterpret_cast<sockaddr*>(&a),&length)==0?ntohs(a.sin_port):0;
}
void Transport::finish_send(Socket s,const Hooks& hooks,const char* state,bool graceful){
    auto it=connections.find(s);if(it==connections.end())return;
    const auto ip=it->second.ip;close_conn(s,graceful);hooks.status(ip,state);
}
void Transport::send_more(Socket s,const Hooks& hooks){
    auto it=connections.find(s);if(it==connections.end())return;
    auto& c=it->second;
    if(c.connecting)return;
    if(!hooks.may_send(c.ip)){finish_send(s,hooks,"Send Cancelled");return;}
    // Bound work per pump; large payloads cannot monopolize the UI thread.
    size_t budget=transport_policy::io_budget;
    while(c.sent<c.data.size()&&budget){
        const auto count=std::min(budget,c.data.size()-c.sent);
        int n=sp::send_bytes(s,c.data.data()+c.sent,static_cast<int>(count));
        if(n>0){c.sent+=n;budget-=n;continue;}
        if(n<0&&sp::would_block())return;
        finish_send(s,hooks,"Send Error");hooks.diagnostic("Client send error");return;
    }
    if(c.sent==c.data.size()){
        const bool ok=sp::finish(s);
        finish_send(s,hooks,ok?"Sent Clipboard":"Send Error",ok);
        if(ok)hooks.diagnostic("Finished sending data, closing Client socket");
    }
}
void Transport::send_to(const Peer& p,const std::string& text,const Hooks& hooks,unsigned short remote_port){
    const auto address=sp::resolve_ipv4(p.ip);
    if(listener==sp::invalid||busy()||full()||!transport_policy::valid_payload(text)||!address||*address=="255.255.255.255"||!hooks.may_send(p.ip))return;
    Socket s=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if(s==sp::invalid){hooks.status(p.ip,"Send Error");return;}
    if(!sp::nonblocking(s)){sp::close(s);hooks.status(p.ip,"Send Error");return;}
    sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(remote_port);inet_pton(AF_INET,address->c_str(),&a.sin_addr);
    Connection c{};c.outgoing=true;c.connecting=true;c.ip=p.ip;c.data=text;c.born=sp::ticks();
    connections.emplace(s,std::move(c));hooks.status(p.ip,"Connecting");
    if(connect(s,reinterpret_cast<sockaddr*>(&a),sizeof(a))==0){connections.at(s).connecting=false;return;}
    if(!sp::connect_pending())finish_send(s,hooks,"Send Error");
}
bool Transport::accept_peer(const Hooks& hooks){
    sockaddr_in a{};sp::Length len=sizeof(a);Socket s=accept(listener,reinterpret_cast<sockaddr*>(&a),&len);if(s==sp::invalid)return false;
    const char* address=inet_ntoa(a.sin_addr);
    if(!address||transport_policy::incoming_full(connections.size(),busy())||!hooks.allow(address)||!sp::nonblocking(s)){sp::close(s);return true;}
    Connection c{};c.ip=address;c.born=sp::ticks();connections.emplace(s,std::move(c));return true;
}
void Transport::receive(Socket s,const Hooks& hooks){
    auto it=connections.find(s);if(it==connections.end())return;
    auto& c=it->second;char buffer[8192];size_t budget=transport_policy::io_budget;
    if(!hooks.allow(c.ip)){close_conn(s);return;}
    while(budget){
        int n=static_cast<int>(recv(s,buffer,static_cast<int>(std::min(budget,sizeof(buffer))),0));
        if(n>0){if(!c.incoming.append(std::string_view(buffer,static_cast<size_t>(n)))){close_conn(s);return;}budget-=n;continue;}
        if(n==0){
            auto payload=c.incoming.finish(true);const auto ip=c.ip;close_conn(s,true);
            if(payload&&hooks.allow(ip))hooks.received(ip,*payload);
            return;
        }
        if(sp::would_block())return;
        close_conn(s);return;
    }
}
void Transport::pump(const Hooks& hooks,std::uint32_t now){
    if(listener==sp::invalid)return;
    // Snapshot the current handles. Callbacks may stop the transport, but do not
    // start it or create new connections inside pump(). No queued socket events.
    std::vector<Socket> current;current.reserve(connections.size());
    for(const auto& entry:connections)current.push_back(entry.first);
    for(Socket s:current){
        auto it=connections.find(s);if(it==connections.end())continue;
        auto& c=it->second;
        const bool permitted=c.outgoing?hooks.may_send(c.ip):hooks.allow(c.ip);
        if(!permitted||transport_policy::expired(now,c.born)){
            if(c.outgoing)finish_send(s,hooks,permitted?"Send Error":"Send Cancelled");else close_conn(s);
            continue;
        }
        const auto ready=sp::readiness(s,!c.outgoing,c.outgoing);
        if(ready.failed||ready.error){if(c.outgoing)finish_send(s,hooks,"Send Error");else close_conn(s);continue;}
        if(c.outgoing&&ready.write){
            if(c.connecting){if(!sp::socket_ok(s)){finish_send(s,hooks,"Send Error");continue;}c.connecting=false;}
            send_more(s,hooks);
        }else if(!c.outgoing&&ready.read)receive(s,hooks);
    }
    if(listener==sp::invalid)return;
    // Reserve a connection slot for the sequential outbound sender.
    for(unsigned i=0;i<transport_policy::accept_budget;++i){
        if(!accept_peer(hooks))break;
    }
}
}
