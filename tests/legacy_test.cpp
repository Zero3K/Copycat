#include "legacy_settings.hpp"
#include <sstream>
#include <iostream>
#define CHECK(x) do { if(!(x)){std::cerr<<"Failed: " #x <<" at "<<__LINE__<<'\n';return 1;} }while(0)
int main(){using namespace copycat;
    std::istringstream in("True\r\n 1 \r\n 0 \r\n192.168.1.2\r\nMy PC\r\nTrue\r\n192.168.1.3\r\n(unknown)\r\nFalse\r\n");
    LegacySettings s;CHECK(read_legacy_settings(in,s));CHECK(s.visible&&s.auth&&!s.auto_host);CHECK(s.peers.size()==2);CHECK(s.peers[0].checked&&s.peers[0].host=="My PC");CHECK(!s.peers[1].checked&&s.peers[1].host.empty());
    std::ostringstream out;CHECK(write_legacy_settings(out,s));std::istringstream round(out.str());LegacySettings t;CHECK(read_legacy_settings(round,t));CHECK(t.peers.size()==2&&t.peers[0].host==s.peers[0].host&&t.peers[0].checked);
    for(const char* bad:{"True\n1\n","True\n1\n0\n1.2.3.4\nhost\n","True\n1\n0\n999.2.3.4\nhost\nTrue\n","True\n1\n0\n1.2.3.4\nhost\nTrue\n1.2.3.4\nhost\nFalse\n"}){std::istringstream b(bad);CHECK(!read_legacy_settings(b,t));CHECK(t.peers.size()==2);}
    CHECK(!record_received_peer(t.peers,"192.168.1.4",true));CHECK(record_received_peer(t.peers,"192.168.1.3",true));CHECK(!t.peers[1].checked);CHECK(record_received_peer(t.peers,"192.168.1.4",false));CHECK(!t.peers.back().checked&&t.peers.back().status=="Received Clipboard");CHECK(!record_received_peer(t.peers,"bad",false));
    std::istringstream empty("False\n 0 \n 1 \n");CHECK(read_legacy_settings(empty,t));CHECK(!t.visible&&!t.auth&&t.auto_host&&t.peers.empty());
}
