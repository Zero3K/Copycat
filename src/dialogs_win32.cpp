#include "dialogs_win32.hpp"
#include "machine_reference.hpp"
#include "resource.h"
#include <commdlg.h>
namespace copycat::win32 {
namespace {
struct MachineDialog {const std::vector<Peer>& peers;std::string result;};
INT_PTR CALLBACK add_machine_dialog(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_INITDIALOG){SetWindowLongPtrA(h,DWLP_USER,l);SendDlgItemMessageA(h,IDC_MACHINE_IP,EM_SETLIMITTEXT,64,0);return TRUE;}
    if(m!=WM_COMMAND)return FALSE;
    if(LOWORD(w)==IDCANCEL){EndDialog(h,IDCANCEL);return TRUE;}
    if(LOWORD(w)!=IDOK)return FALSE;
    auto* context=reinterpret_cast<MachineDialog*>(GetWindowLongPtrA(h,DWLP_USER));
    if(!context){EndDialog(h,IDCANCEL);return TRUE;}
    char b[65]{};GetDlgItemTextA(h,IDC_MACHINE_IP,b,sizeof(b));std::string ip=b;
    switch(machine::add_result(context->peers,ip)){
    case machine::AddResult::invalid:MessageBoxA(h,"Please enter a valid IP address!\nIP Address should be in the following format: xxx.xxx.xxx.xxx","Add Clipboard Mirror",MB_ICONWARNING);return TRUE;
    case machine::AddResult::duplicate:{const auto message=machine::original_duplicate_warning(context->peers,ip);MessageBoxA(h,message?message->c_str():"The IP address already exists in the list.","Copycat",MB_ICONWARNING);return TRUE;}
    case machine::AddResult::full:MessageBoxA(h,"The mirror list is full.","Copycat",MB_ICONWARNING);return TRUE;
    default:break;
    }
    context->result=std::move(ip);EndDialog(h,IDOK);return TRUE;
}
}
std::optional<std::string> prompt_machine(HWND owner,const std::vector<Peer>& peers){
    MachineDialog context{peers,{}};
    const auto result=DialogBoxParamA(GetModuleHandleA(nullptr),MAKEINTRESOURCEA(IDD_ADD_MACHINE),owner,add_machine_dialog,reinterpret_cast<LPARAM>(&context));
    if(result==-1)MessageBoxA(owner,"Could not open the Add Machine dialog.","Copycat",MB_ICONERROR);
    if(result!=IDOK)return std::nullopt;
    return std::move(context.result);
}
std::optional<std::string> prompt_settings_path(HWND owner,bool exporting){
    char filename[MAX_PATH]="settings.dat";OPENFILENAMEA ofn{};
    ofn.lStructSize=sizeof(ofn);ofn.hwndOwner=owner;ofn.lpstrFile=filename;ofn.nMaxFile=MAX_PATH;
    ofn.lpstrFilter="Copycat settings (*.dat)\0*.dat\0All files (*.*)\0*.*\0";ofn.lpstrDefExt="dat";
    ofn.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|(exporting?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if(exporting?GetSaveFileNameA(&ofn):GetOpenFileNameA(&ofn))return std::string(filename);
    if(CommDlgExtendedError())MessageBoxA(owner,"Could not open the settings file dialog.","Copycat",MB_ICONERROR);
    return std::nullopt;
}
}
