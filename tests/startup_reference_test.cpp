#include "startup_reference.hpp"
#include <cassert>
using namespace copycat::startup;
int main(){
    assert(choose_route(false,false)==Route::normal);
    assert(choose_route(true,false)==Route::duplicate);
    assert(choose_route(false,true)==Route::uninstall);
    assert(choose_route(true,true)==Route::uninstall);
    assert(uninstall_requested("uninstall")&&uninstall_requested("UNINSTALL"));
    assert(!uninstall_requested("/uninstall")&&!uninstall_requested("uninstall extra")&&!uninstall_requested(""));
    assert(directory_prefix("C:\\")=="C:\\");
    assert(settings_path("C:\\Copycat")=="C:\\Copycat\\settings.dat");
    assert(executable_path("C:\\Copycat\\","Copycat")=="C:\\Copycat\\Copycat.exe");
    auto meta=update_metadata("Copycat","C:\\Copycat","Copycat",1,0,17);
    assert(meta[0].key=="SOFTWARE\\r2studios\\Copycat"&&meta[0].name.empty());
    assert(meta[0].data=="C:\\Copycat\\Copycat.exe");
    assert(meta[1].name=="Version"&&meta[1].data=="1.0.17");
    auto plan=uninstall_plan("Copycat","C:\\Copycat");
    assert(plan[0].operation==Operation::delete_value&&plan[0].name.empty());
    assert(plan[1].name=="Version"&&plan[2].operation==Operation::delete_key);
    assert(plan[3].operation==Operation::delete_file&&plan[3].key==settings_path("C:\\Copycat"));
    assert(read_autostart("Copycat").name=="AutoStart");
    assert(save_autostart("Copycat",true).data=="1"&&save_autostart("Copycat",false).data=="0");
    assert(run_entry("Copycat",true,"command").data=="command");
    assert(run_entry("Copycat",false,"command").operation==Operation::delete_value);
}
