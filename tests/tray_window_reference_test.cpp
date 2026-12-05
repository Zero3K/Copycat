#include "tray_window_reference.hpp"
#include <cassert>
#include <string>
#include <vector>
int main() {
    using namespace copycat;
    OriginalTrayWindowReference wnd;
    std::vector<std::string> events;
    auto reg=[&](const char* name) {
        assert(wnd.attempted_registration());
        assert(std::string(name)=="TaskbarCreated"); events.push_back("register"); return 0xc001u;
    };
    auto process=[&](std::uintptr_t w, std::intptr_t l) {
        assert(w==17 && l==0x205); events.push_back("process");
    };
    auto recreate=[&]{events.push_back("recreate");};
    auto def=[&](std::uint32_t, std::uintptr_t, std::intptr_t) {events.push_back("default"); return -19;};
    assert(wnd.dispatch(0x405,17,0x205,reg,process,recreate,def)==-19);
    assert(wnd.taskbar_message()==0xc001u);
    assert(wnd.dispatch(0xc001,0,0,reg,process,recreate,def)==-19);
    assert(wnd.dispatch(0x123,0,0,reg,process,recreate,def)==-19);
    assert((events==std::vector<std::string>{"register","process","default","recreate","default","default"}));
    assert(tray_window_action(0x405,0x405)==TrayWindowAction::process_message);
    assert(tray_window_action(0xc001,0xc001)==TrayWindowAction::recreate_icon);
    assert(tray_window_action(0,0)==TrayWindowAction::none);
    assert(tray_window_action(0x123,0xc001)==TrayWindowAction::none);
    // The original registration flag prevents retries even on failure.
    OriginalTrayWindowReference failed; int calls=0; events.clear();
    auto badreg=[&](const char*){++calls;return 0u;};
    failed.dispatch(0x123,0,0,badreg,process,recreate,def);
    failed.dispatch(0,0,0,badreg,process,recreate,def);
    assert(calls==1 && failed.attempted_registration() && failed.taskbar_message()==0);
    assert((events==std::vector<std::string>{"default","recreate","default"}));
}
