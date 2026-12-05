#include "mirror_list_win32.hpp"
#include <windowsx.h>
#include <commctrl.h>
#include "machine_reference.hpp"
#include "form_layout.hpp"
namespace copycat::win32 {
bool configure_mirror_list(HWND list){
        ListView_SetExtendedListViewStyle(list,LVS_EX_CHECKBOXES|LVS_EX_FULLROWSELECT);
        LVCOLUMNA col{};col.mask=LVCF_TEXT|LVCF_WIDTH;col.cx=210;col.pszText=const_cast<char*>(layout::machine_column);if(SendMessageA(list,LVM_INSERTCOLUMNA,0,(LPARAM)&col)==-1)return false;col.cx=145;col.pszText=const_cast<char*>(layout::status_column);if(SendMessageA(list,LVM_INSERTCOLUMNA,1,(LPARAM)&col)==-1)return false;
    return true;
}
bool display_mirror_status(HWND list,int index,std::string& status){
    LVITEMA sub{};sub.iSubItem=1;sub.pszText=status.data();
    return SendMessageA(list,LVM_SETITEMTEXTA,index,(LPARAM)&sub)!=FALSE;
}
bool populate_mirror_list(HWND list,std::vector<Peer>& peers,const std::string& preserve_ip){
    if(!ListView_DeleteAllItems(list)) {return false;}
    for(int i=0;i<(int)peers.size();++i){
        auto& p=peers[i]; std::string label=machine::visible_label(p);
        LVITEMA item{}; item.mask=LVIF_TEXT; item.iItem=i; item.pszText=label.data();
        if(SendMessageA(list,LVM_INSERTITEMA,0,(LPARAM)&item)!=i){
            return false;
        }
        if(!display_mirror_status(list,i,p.status))return false;
        ListView_SetCheckState(list,i,p.checked);
        if((ListView_GetCheckState(list,i)!=0)!=p.checked){
            return false;
        }
        if(!preserve_ip.empty() && p.ip==preserve_ip) ListView_SetItemState(list,i,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
    }
    return true;
}
void read_mirror_checks(HWND list,std::vector<Peer>& peers){for(int i=0;i<(int)peers.size();++i)peers[i].checked=ListView_GetCheckState(list,i)!=0;}
int selected_mirror(HWND list){return ListView_GetNextItem(list,-1,LVNI_SELECTED);}
POINT mirror_menu_position(HWND list,LPARAM l){
        POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)};
        if(p.x==-1 && p.y==-1){RECT r{};GetWindowRect(list,&r);p={r.left+12,r.top+24};}
        else {POINT client=p;ScreenToClient(list,&client);LVHITTESTINFO hit{};hit.pt=client;
            int i=ListView_HitTest(list,&hit);if(i>=0)ListView_SetItemState(list,i,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);}
    return p;
}
}
