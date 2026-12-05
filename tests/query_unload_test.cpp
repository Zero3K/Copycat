#include "form_reference.hpp"
#include <cassert>
#include <string>
int main(){
    using namespace copycat;
    static_assert(toggle_visibility_action(true)==VisibilityAction::hide);
    static_assert(toggle_visibility_action(false)==VisibilityAction::show);
    for(int mode=0;mode<=5;++mode)for(bool exit:{false,true})for(bool tray:{false,true}){
        short cancel=7;std::string events;
        apply_original_query_unload(mode,exit,tray,cancel,
            [&]{events+='H';},[&]{events+='R';},[&]{events+='C';});
        if(mode==0&&!exit){assert(cancel==1 && events=="H");}
        else {assert(cancel==7);assert(events==(tray?"RC":""));}
    }
    // Active native UI retains its accessibility safeguard when tray is absent.
    assert(!hide_on_close(false,false));
    assert(hide_on_close(false,true));
    assert(!hide_on_close(true,true));
}
