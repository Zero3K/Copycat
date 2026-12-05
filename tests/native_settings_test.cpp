#include "legacy_settings.hpp"
#include <cassert>
#include <sstream>
using namespace copycat;
int main(){
    LegacySettings s;
    const std::string head="Copycat reconstruction settings 1\r\n1 0\r\n";
    std::istringstream old(head+"1 192.168.1.2\r\n0 192.168.1.3");
    assert(read_native_or_legacy_settings(old,s));
    assert(s.auth&&!s.auto_host&&s.peers.size()==2&&s.peers[0].checked&&!s.peers[1].checked);
    for(const auto& tail:{std::string("1 192.168.1.2\n1 192.168.1.2\n"),std::string("1 255.255.255.255\n"),std::string("1\n"),std::string("1 192.168.1.4 junk\n"),std::string(1025,'x')}){
        std::istringstream bad(head+tail);assert(!read_native_or_legacy_settings(bad,s));assert(s.peers.size()==2&&s.peers[0].ip=="192.168.1.2");
    }
    std::istringstream malformed("Copycat reconstruction settings 1\n0 0 extra\n");assert(!read_native_or_legacy_settings(malformed,s));
    std::istringstream legacy("True\n1\n0\n192.168.1.5\nHost\nTrue\n");assert(read_native_or_legacy_settings(legacy,s));assert(s.peers.size()==1&&s.peers[0].host=="Host");
    std::ostringstream canonical;assert(write_legacy_settings(canonical,s));std::istringstream roundtrip(canonical.str());assert(read_native_or_legacy_settings(roundtrip,s));
    std::istringstream huge(std::string(100000,'z'));assert(!read_native_or_legacy_settings(huge,s));assert(huge.tellg()<2048);
}
