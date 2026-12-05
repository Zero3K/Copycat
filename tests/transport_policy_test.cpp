#include "transport_policy.hpp"
#include <cassert>
#include <limits>
int main(){
    using namespace copycat::transport_policy;
    assert(!incoming_full(62,false));assert(incoming_full(63,false));assert(!incoming_full(63,true));assert(incoming_full(64,true));
    assert(io_budget<copycat::max_text);assert(accept_budget>0);
    assert(!full(63));assert(full(64));assert(full(65));
    assert(!expired(15000,0));assert(expired(15001,0));
    const auto born=std::numeric_limits<std::uint32_t>::max()-5;
    assert(!expired(5,born));assert(expired(15000,born));
    assert(!valid_payload(""));assert(valid_payload("test"));
    assert(!valid_payload(std::string_view("a\0b",3)));
    assert(valid_payload(std::string(copycat::max_text,'a')));
    assert(!valid_payload(std::string(copycat::max_text+1,'a')));
}
