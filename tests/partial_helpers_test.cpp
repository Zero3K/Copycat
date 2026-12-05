#include "lookup_flow_reference.hpp"
#include "machine_reference.hpp"
#include "registry_decode.hpp"
#include <cassert>
int main(){
    using namespace copycat;
    auto p=original_lookup_plan(false,0,false,0,0);
    assert(p.outcome==LookupOutcome::startup_failed&&!p.lookup_called&&!p.cleanup_called);
    p=original_lookup_plan(true,0xffffffffu,false,0,0);
    assert(p.outcome==LookupOutcome::invalid_address&&p.invalid_address_message&&!p.cleanup_called);
    p=original_lookup_plan(true,0x0100007fu,false,0,0);
    assert(p.outcome==LookupOutcome::no_name&&p.lookup_called&&p.cleanup_called&&!p.cleanup_warning);
    p=original_lookup_plan(true,0x0100007fu,true,0,1);
    assert(p.outcome==LookupOutcome::no_name&&p.cleanup_warning);
    p=original_lookup_plan(true,0x0100007fu,true,4,1);
    assert(p.outcome==LookupOutcome::found&&p.cleanup_warning);
    assert(original_hostname_display({}).empty());
    assert(original_hostname_display(std::string("host"))=="host");
    std::vector<Peer> peers{{"192.0.2.1","host"},{"192.0.2.2",""}};
    using namespace machine;
    assert(original_duplicate_warning(peers,"192.0.2.1")->find("\r\nIP:192.0.2.1\r\nHostName:host")!=std::string::npos);
    assert(original_duplicate_warning(peers,"192.0.2.2")->find("HostName:")==std::string::npos);
    assert(!original_duplicate_warning(peers,"192.0.2.3"));
    assert(!original_duplicate_warning(peers,"host"));
    using namespace recovered;
    assert(original_registry_write_count(u"\u00e9")==1);
    assert(original_registry_write_count(u"\U0001f600")==2);
    assert(original_registry_write_count(u"")==0);
    assert(native_registry_write_count("")==1);
    assert(native_registry_write_count("abc")==4);
    assert(!native_registry_write_count(std::string_view("a\0b",3)));
    assert(!native_registry_write_count(std::string(1024*1024,'a')));
}
