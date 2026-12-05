#include "tray_reference.hpp"
#include <cassert>
#include <tuple>
#include <vector>
int main() {
    using Event=std::tuple<unsigned,bool,std::int16_t>;
    std::vector<Event> events;
    auto record=[&](unsigned index,bool hasButton,std::int16_t button){events.emplace_back(index,hasButton,button);};
    copycat::raise_original_tray_event(0x1ff,record);
    for(unsigned i=0x200;i<=0x209;++i)copycat::raise_original_tray_event(i,record);
    copycat::raise_original_tray_event(0x20a,record);
    copycat::raise_original_tray_event(0xffffffffu,record);
    const std::vector<Event> expected={{1,false,0},{3,true,1},{2,true,1},{4,true,1},{3,true,2},{2,true,2},{4,true,2},{3,true,4},{2,true,4},{4,true,4}};
    assert(events==expected);
}
