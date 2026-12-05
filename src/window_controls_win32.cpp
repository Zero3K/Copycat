#include "window_controls_win32.hpp"
#include "mirror_list_win32.hpp"
#include "form_layout.hpp"
#include <windowsx.h>
#include <commctrl.h>
namespace copycat::win32 {
bool create_window_controls(HWND parent,WindowControls& out){
    HWND list=nullptr,auth=nullptr,start=nullptr,autohost=nullptr;
    auto control=[&](const char* cls,const char* text,DWORD style,int x,int y,int w,int h,int id){
        HWND c=CreateWindowExA(0,cls,text,WS_CHILD|WS_VISIBLE|style,x,y,w,h,parent,(HMENU)(INT_PTR)id,GetModuleHandleA(nullptr),nullptr);
        if(c)SendMessageA(c,WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),TRUE);
        return c;
    };
        const auto options=layout::options_frame_pixels, mirrors=layout::mirror_frame_pixels;
        if(!control("BUTTON","Options",BS_GROUPBOX,options.x,options.y,options.w,options.h,0) ||
           !control("BUTTON","Clipboard Mirrors",BS_GROUPBOX,mirrors.x,mirrors.y,mirrors.w,mirrors.h,0))return false;
        const auto a=layout::add_pixels;
        if(!control("BUTTON","&Add Machine",BS_PUSHBUTTON|WS_TABSTOP,a.x,a.y,a.w,a.h,ID_ADD))return false;
        const auto r=layout::list_pixels;
        list=control(WC_LISTVIEWA,"",LVS_REPORT|LVS_SINGLESEL|WS_BORDER|WS_TABSTOP,r.x,r.y,r.w,r.h,ID_LIST);
        if(!list)return false;
        if(!configure_mirror_list(list))return false;
        const auto ac=layout::auth_pixels, hc=layout::host_pixels;
        // Retain wider text areas and 16px height with the native GUI font.
        auth=control("BUTTON","Only receive clipboards from those on my list",BS_AUTOCHECKBOX|WS_TABSTOP,ac.x,ac.y,368,16,ID_AUTH);if(!auth)return false;Button_SetCheck(auth,BST_CHECKED);
        autohost=control("BUTTON","Auto Get Host Name",BS_AUTOCHECKBOX|WS_TABSTOP,hc.x,hc.y,200,16,ID_AUTOHOST);
        if(!control("BUTTON","&Get Host Name",BS_PUSHBUTTON|WS_TABSTOP,24,296,125,25,ID_HOST))return false;
        if(!control("BUTTON","&Remove Selected",BS_PUSHBUTTON|WS_TABSTOP,153,296,130,25,ID_REMOVE))return false;
        start=control("BUTTON","Start sharing",BS_PUSHBUTTON|WS_TABSTOP,12,339,120,28,ID_START);
        if(!control("BUTTON","About",BS_PUSHBUTTON|WS_TABSTOP,306,339,85,28,ID_ABOUT))return false;
        if(!control("BUTTON","Import",BS_PUSHBUTTON|WS_TABSTOP,140,339,75,28,ID_IMPORT))return false;
        if(!control("BUTTON","Export",BS_PUSHBUTTON|WS_TABSTOP,220,339,75,28,ID_EXPORT))return false;
        if(!auth||!autohost||!start)return false;
    out={list,auth,start,autohost};return true;
}
}
