#include "diagnostics_reference.hpp"
#include "machine_reference.hpp"
#include <cassert>
#include <iterator>
int main(){
    using namespace copycat::diagnostics;
    static_assert(!original_debug_default);
    static_assert(menu_checked(0)==0 && menu_checked(1)==-1 && menu_checked(2)==-1);
    static_assert(toggle_menu(-1).checkbox==0 && toggle_menu(0).menu==-1);
    static_assert(toggle_menu(0).checkbox==1 && toggle_menu(-1).menu==0);
    assert(log_line("12/3/2026 10:34:00 PM","Server is listening")=="12/3/2026 10:34:00 PM\tServer is listening\r\n");
    assert(copycat::machine::original_status("10:34:00 PM","Ready")=="(10:34:00 PM) Ready");
    auto path=std::filesystem::current_path()/"diagnostics-reference-test.tmp";
    std::filesystem::remove(path);
    assert(append_log(false,path,"date","ignored") && !std::filesystem::exists(path));
    assert(append_log(true,path,"date1","first"));
    assert(append_log(true,path,"date2","second"));
    {std::ifstream f(path,std::ios::binary);std::string text((std::istreambuf_iterator<char>(f)),{});
    assert(text=="date1\tfirst\r\ndate2\tsecond\r\n");}
    assert(!append_log(true,path/"impossible","date","ignored"));
    std::filesystem::remove(path);
}
