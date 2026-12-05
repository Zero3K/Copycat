#pragma once
#include "win32_ansi.hpp"
#include "core.hpp"
namespace copycat::win32 {
bool configure_mirror_list(HWND list);
bool populate_mirror_list(HWND list,std::vector<Peer>& peers,const std::string& preserve_ip);
void read_mirror_checks(HWND list,std::vector<Peer>& peers);
bool display_mirror_status(HWND list,int index,std::string& status);
int selected_mirror(HWND list);
POINT mirror_menu_position(HWND list,LPARAM l);
}
