#pragma once
#include "socket_platform.hpp"
#include "receive_buffer.hpp"
#include <map>
namespace copycat::win32 {
// Historical namespace retained; socket platform is now selectable for tests.
using socket_platform::Socket;
// Single UI-thread owner. All sockets are nonblocking; pump() uses zero-timeout
// select instead of queued WSAAsyncSelect notifications (socket handles recycle).
class Transport {
public:
    struct Hooks {
        bool (*allow)(const std::string&);
        bool (*may_send)(const std::string&);
        void (*status)(const std::string&,const char*);
        void (*diagnostic)(const char*);
        void (*received)(const std::string&,const std::string&);
    };
    Transport()=default;
    Transport(const Transport&)=delete;
    Transport& operator=(const Transport&)=delete;
    ~Transport(){stop();}
    bool start(unsigned short local_port=port, std::uint32_t bind_address=INADDR_ANY);
    unsigned short bound_port() const;
    void stop();
    bool busy() const;
    bool full() const;
    // Optional clock argument lets integration tests exercise timeout paths
    // without sleeping for the production 15-second interval.
    void pump(const Hooks& hooks,std::uint32_t now=socket_platform::ticks());
    void send_to(const Peer& p,const std::string& text,const Hooks& hooks,
                 unsigned short remote_port=port);
private:
    Socket listener=socket_platform::invalid;
    struct Connection {
        bool outgoing=false,connecting=false;
        std::string ip,data;
        size_t sent=0;
        std::uint32_t born=0;
        ReceiveBuffer incoming;
    };
    std::map<Socket,Connection> connections;
    void close_conn(Socket s,bool graceful=false);
    void finish_send(Socket s,const Hooks& hooks,const char* status,bool graceful=false);
    void send_more(Socket s,const Hooks& hooks);
    bool accept_peer(const Hooks& hooks);
    void receive(Socket s,const Hooks& hooks);
};
}
