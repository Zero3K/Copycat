#include "network_reference.hpp"
#include <cassert>
#include <vector>
using namespace recovered::network;
struct Mock {
    std::vector<std::string> calls;
    std::u16string sent, incoming;
    recovered::network::State* state=nullptr;
    int pumps=0, remaining=2, accepted=0;
    bool stop=false;
    void SendData(const std::u16string& s){calls.push_back("send");sent=s;}
    void GetData(std::u16string& s){calls.push_back("get");s=incoming;}
    void Close(){calls.push_back("close");}
    void DoEvents(){calls.push_back("pump");++pumps;if(stop)state->stopping=true;}
    int State(){return pumps<remaining?7:0;}
    void Listen(){calls.push_back("listen");}
    void Accept(int id){calls.push_back("accept");accepted=id;}
};
int main(){
    recovered::network::State st;st.clipboard=u"text \u00e9";st.send_ok=true;
    Mock m;client_connect(st,m);assert(m.sent==st.clipboard);
    client_send_complete(m);assert(st.send_ok && m.calls.back()=="close");
    socket_error(st,m);assert(!st.send_ok && m.calls.back()=="close");
    m=Mock{};server_connection_request(st,m,12345);
    assert(m.accepted==12345 && (m.calls==std::vector<std::string>{"close","pump","pump","accept"}));
    m=Mock{};server_close(st,m);assert(m.calls.back()=="listen");
    m=Mock{};m.state=&st;m.stop=true;server_connection_request(st,m,10);
    assert(st.stopping && m.accepted==0 && m.pumps==1);
    st.stopping=false;m=Mock{};m.incoming=u"one";int applied=0;
    auto apply=[&](const std::u16string& s){assert(s==m.incoming);++applied;};
    server_data_arrival(st,m,3,false,apply);assert(st.clipboard==u"one" && applied==0);
    m.incoming=u"two";server_data_arrival(st,m,3,true,apply);
    assert(st.clipboard==u"two" && applied==1);
    m.incoming=u"three";server_data_arrival(st,m,5,true,apply);
    assert(st.clipboard==u"three" && applied==2); // separate events, no append
}
