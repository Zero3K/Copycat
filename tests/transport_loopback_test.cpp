#include "transport_win32.hpp"
#include "transport_policy.hpp"
#include <cassert>
#include <chrono>
#include <thread>
#include <utility>
using namespace copycat;
using copycat::win32::Transport;
namespace sp=copycat::socket_platform;
static bool allow_receive=true,allow_send=true;
static std::vector<std::string> delivered, statuses;
static bool allow(const std::string& ip){return allow_receive&&ip=="127.0.0.1";}
static bool may_send(const std::string& ip){return allow_send&&ip=="127.0.0.1";}
static void status(const std::string&,const char* text){statuses.emplace_back(text);}
static void diagnostic(const char*){}
static void receive(const std::string& ip,const std::string& text){assert(ip=="127.0.0.1");delivered.push_back(text);}
static const Transport::Hooks hooks{allow,may_send,status,diagnostic,receive};
static void tick(Transport& tx,Transport& rx){tx.pump(hooks);rx.pump(hooks);std::this_thread::sleep_for(std::chrono::milliseconds(2));}
template<class Condition> static void until(Transport& tx,Transport& rx,Condition done){
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
    while(!done()&&std::chrono::steady_clock::now()<deadline)tick(tx,rx);
    assert(done());
}
static void drain(Transport& tx,Transport& rx){for(int i=0;i<50;++i)tick(tx,rx);}
static sp::Socket connect_raw(unsigned short port){
    auto s=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);assert(s!=sp::invalid);
    sockaddr_in a{};a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);a.sin_port=htons(port);
    assert(connect(s,reinterpret_cast<sockaddr*>(&a),sizeof(a))==0);return s;
}
int main(){
#ifdef _WIN32
    WSADATA data{};assert(WSAStartup(MAKEWORD(2,2),&data)==0);
#endif
    {
        Transport tx,rx;assert(tx.start(0,INADDR_LOOPBACK));assert(rx.start(0,INADDR_LOOPBACK));
        const auto port=rx.bound_port();assert(port!=0&&port!=tx.bound_port());
        Transport duplicate;assert(!duplicate.start(port,INADDR_LOOPBACK));
        const Peer peer{"127.0.0.1","","Ready",true};
        // Real TCP transfer with multiple bounded pump iterations.
        std::string text(max_text,'x');text[0]='A';text.back()='Z';
        tx.send_to(peer,text,hooks,port);assert(tx.busy());
        until(tx,rx,[&]{return !tx.busy()&&delivered.size()==1;});
        assert(delivered[0]==text&&statuses.back()=="Sent Clipboard");
        // Two TCP fragments must not be published until orderly EOF.
        auto raw=connect_raw(port);assert(sp::send_bytes(raw,"ab",2)==2);drain(tx,rx);assert(delivered.size()==1);
        assert(sp::send_bytes(raw,"cd",2)==2);drain(tx,rx);assert(delivered.size()==1);
        assert(sp::finish(raw));sp::close(raw);until(tx,rx,[&]{return delivered.size()==2;});assert(delivered.back()=="abcd");
        // Empty, embedded NUL and reset connections must never publish.
        raw=connect_raw(port);assert(sp::finish(raw));sp::close(raw);drain(tx,rx);assert(delivered.size()==2);
        raw=connect_raw(port);assert(sp::send_bytes(raw,"a\0b",3)==3);sp::finish(raw);sp::close(raw);drain(tx,rx);assert(delivered.size()==2);
        raw=connect_raw(port);assert(sp::send_bytes(raw,"partial",7)==7);drain(tx,rx);sp::abort(raw);sp::close(raw);drain(tx,rx);assert(delivered.size()==2);
        // Revocation while a transfer is incomplete aborts it rather than signaling EOF.
        tx.send_to(peer,text,hooks,port);assert(tx.busy());tick(tx,rx);assert(tx.busy());
        allow_send=false;until(tx,rx,[&]{return !tx.busy();});assert(statuses.back()=="Send Cancelled");drain(tx,rx);assert(delivered.size()==2);allow_send=true;
        // Incoming authorization is rechecked after acceptance.
        raw=connect_raw(port);assert(sp::send_bytes(raw,"first",5)==5);drain(tx,rx);allow_receive=false;
        drain(tx,rx);sp::finish(raw);sp::close(raw);drain(tx,rx);assert(delivered.size()==2);allow_receive=true;
        // Expiry of real connected/pending sockets, using a synthetic clock.
        raw=connect_raw(port);assert(sp::send_bytes(raw,"timed out",9)==9);drain(tx,rx);
        rx.pump(hooks,sp::ticks()+16000);sp::finish(raw);sp::close(raw);drain(tx,rx);assert(delivered.size()==2);
        tx.send_to(peer,text,hooks,port);assert(tx.busy());tx.pump(hooks,sp::ticks()+16000);
        assert(!tx.busy()&&statuses.back()=="Send Error");drain(tx,rx);assert(delivered.size()==2);
        // A fresh transfer works after failures and cancellations.
        tx.send_to(peer,"again",hooks,port);until(tx,rx,[&]{return !tx.busy()&&delivered.size()==3;});assert(delivered.back()=="again");
        tx.stop();rx.stop();assert(!tx.busy()&&tx.bound_port()==0&&rx.bound_port()==0);
        assert(rx.start(0,INADDR_LOOPBACK));assert(rx.bound_port()!=0);rx.stop();
    }
#ifdef _WIN32
    assert(WSACleanup()==0);
#endif
}
