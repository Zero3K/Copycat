#include "tray_reference.hpp"
#include <cassert>
#include <vector>
int main(){
    using namespace copycat;
    assert(tray_callback==0x405);
    assert(decode_tray_message(0x200).event==TrayEvent::move);
    for(unsigned b=0;b<3;++b){
        unsigned base=0x201+3*b;
        assert(decode_tray_message(base).event==TrayEvent::down);
        assert(decode_tray_message(base+1).event==TrayEvent::up);
        assert(decode_tray_message(base+2).event==TrayEvent::double_click);
        for(unsigned i=0;i<3;++i)assert(decode_tray_message(base+i).button==(1u<<b));
    }
    assert(decode_tray_message(0x1ff).event==TrayEvent::none);
    assert(decode_tray_message(0x20a).event==TrayEvent::none);
    TrayLifecycle t;std::vector<unsigned> calls;bool success=true;
    auto notify=[&](unsigned op){calls.push_back(op);return success;};
    assert(!t.recreate(notify));assert(calls.empty());
    assert(t.add(notify));assert(t.present()&&t.desired());
    assert(t.add(notify));assert(t.modify(notify));
    success=false;assert(!t.recreate(notify));assert(t.desired()&&!t.present());
    assert(!t.modify(notify));success=true;assert(t.recreate(notify));
    t.remove(notify);t.remove(notify);assert(!t.recreate(notify));
    assert(!t.present()&&!t.desired());assert((calls==std::vector<unsigned>{0,1,0,0,2}));
}
