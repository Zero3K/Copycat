#include "form_reference.hpp"
#include <string_view>
#include <cassert>
int main(){
 using namespace copycat;
 static_assert(clipboard_poll_ms==1000);
 static_assert(tray_menu.size()==6 && mirror_menu.size()==3);
 assert(std::string_view(tray_menu[0].caption)=="Show/Hide");
 assert(tray_menu[1].action==FormAction::authorization);
 assert(tray_menu[2].action==FormAction::separator && tray_menu[4].action==FormAction::separator);
 assert(tray_menu.back().action==FormAction::exit);
 assert(mirror_menu[0].action==FormAction::hostname && mirror_menu[2].action==FormAction::remove);
 assert(hide_on_close(false,true));
 assert(!hide_on_close(true,true));
 assert(!hide_on_close(false,false));
}
