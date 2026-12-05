#include "legacy_settings.hpp"
#include <sstream>
#include <iostream>
#define CHECK(x) do { if(!(x)){std::cerr<<"Failed: " #x <<" at "<<__LINE__<<'\n';return 1;} }while(0)
int main(){using namespace copycat;
    LegacySettings s;
    std::istringstream cr("True\r1\r0\r1.2.3.4\rhost, with \"quotes\"\rTrue");
    CHECK(read_legacy_settings(cr,s));CHECK(s.peers.size()==1&&s.peers[0].host=="host, with \"quotes\"");
    std::istringstream maxline("True\n1\n0\n1.2.3.4\n"+std::string(1024,'x')+"\nFalse\n");
    CHECK(read_legacy_settings(maxline,s));CHECK(s.peers[0].host.size()==1024);
    std::istringstream oversize("True\n1\n0\n1.2.3.4\n"+std::string(100000,'x')+"\nFalse\n");
    CHECK(!read_legacy_settings(oversize,s));CHECK(s.peers[0].host.size()==1024);CHECK(oversize.tellg()<2048);
    std::istringstream broadcast("True\n1\n0\n255.255.255.255\nHost\nTrue\n");CHECK(!read_legacy_settings(broadcast,s));
    std::istringstream nul(std::string("True\n1\n0\n1.2.3.4\nHost")+'\0'+"x\nTrue\n");CHECK(!read_legacy_settings(nul,s));
    std::istringstream fail;fail.setstate(std::ios::badbit);CHECK(!read_legacy_settings(fail,s));
    std::istringstream nofinal("True\n1\n0");CHECK(read_legacy_settings(nofinal,s));CHECK(s.peers.empty());
    s.peers.push_back({"255.255.255.255","","Ready",true});std::ostringstream out;CHECK(!write_legacy_settings(out,s));CHECK(out.str().empty());
}
