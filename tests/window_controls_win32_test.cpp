#include "window_controls_win32.hpp"
#include "mirror_list_win32.hpp"
#include <windowsx.h>
#include <commctrl.h>
#include <cassert>
#include <string>
using namespace copycat;
using namespace copycat::win32;
int main(){
    // Hidden, test-owned window; no tray icon, real clipboard or user settings.
    INITCOMMONCONTROLSEX cc{sizeof(cc),ICC_LISTVIEW_CLASSES};assert(InitCommonControlsEx(&cc));
    HINSTANCE instance=GetModuleHandleA(nullptr);
    assert(LoadIconA(instance,MAKEINTRESOURCEA(101)));
    HWND parent=CreateWindowExA(0,"STATIC","Copycat test",WS_OVERLAPPEDWINDOW,0,0,420,430,nullptr,nullptr,instance,nullptr);
    assert(parent);
    WindowControls controls;assert(create_window_controls(parent,controls));
    assert(controls.auth&&controls.autohost&&controls.start&&controls.list);
    assert(Button_GetCheck(controls.auth)==BST_CHECKED);
    assert(Button_GetCheck(controls.autohost)==BST_UNCHECKED);
    char text[128]{};
    GetWindowTextA(controls.start,text,sizeof(text));assert(std::string(text)=="Start sharing");
    assert((ListView_GetExtendedListViewStyle(controls.list)&LVS_EX_CHECKBOXES)!=0);
    LVCOLUMNA col{};col.mask=LVCF_TEXT;col.pszText=text;col.cchTextMax=sizeof(text);
    assert(SendMessageA(controls.list,LVM_GETCOLUMNA,0,reinterpret_cast<LPARAM>(&col)));assert(std::string(text)=="Machine");
    assert(SendMessageA(controls.list,LVM_GETCOLUMNA,1,reinterpret_cast<LPARAM>(&col)));assert(std::string(text)=="Status");
    std::vector<Peer> peers{{"192.0.2.1","example","Ready",true},{"192.0.2.2","","Ready",false}};
    assert(populate_mirror_list(controls.list,peers,"192.0.2.2"));
    assert(ListView_GetItemCount(controls.list)==2&&selected_mirror(controls.list)==1);
    assert(ListView_GetCheckState(controls.list,0)&&!ListView_GetCheckState(controls.list,1));
    ListView_SetCheckState(controls.list,0,FALSE);ListView_SetCheckState(controls.list,1,TRUE);
    read_mirror_checks(controls.list,peers);assert(!peers[0].checked&&peers[1].checked);
    peers[1].status="Updated";assert(display_mirror_status(controls.list,1,peers[1].status));
    LVITEMA item{};item.iSubItem=1;item.pszText=text;item.cchTextMax=sizeof(text);
    assert(SendMessageA(controls.list,LVM_GETITEMTEXTA,1,reinterpret_cast<LPARAM>(&item))>0);assert(std::string(text)=="Updated");
    assert(DestroyWindow(parent));
}
