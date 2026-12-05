#include "core.hpp"
#include <cassert>
int main() {
    using namespace copycat;
    assert(valid_ip("192.168.1.100")); assert(valid_ip("0.0.0.0"));
    assert(!valid_ip("256.0.0.0")); assert(!valid_ip("1.2.3"));
    assert(!valid_ip("1.2.3.4.5")); assert(!valid_ip("1..3.4"));
    std::vector<Peer> p{{"127.0.0.1","localhost"}};
    assert(known(p,"127.0.0.1")); assert(!known(p,"127.0.0.2"));
    ClipboardState c; assert(!c.changed("initial")); assert(!c.changed("initial"));
    assert(c.changed("local")); assert(c.changed("")); assert(!c.changed("")); assert(c.changed("local")); c.seed("received"); assert(!c.changed("received"));
}
