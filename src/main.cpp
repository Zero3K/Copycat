// Native Win32 behavioral reconstruction of Copycat 1.0 build 17.
// See README for departures from the original VB6 executable.
#include "win32_ansi.hpp"
#include <windowsx.h>
#include <commctrl.h>
#include <shellapi.h>
#include "clipboard_win32.hpp"
#include "legacy_settings.hpp"
#include "send_batch.hpp"
#include "transport_win32.hpp"
#include "transport_policy.hpp"
#include "mirror_list_win32.hpp"
#include "tray_win32.hpp"
#include "winsocks_reference.hpp"
#include "form_reference.hpp"
#include "form_layout.hpp"
#include "machine_reference.hpp"
#include "diagnostics_reference.hpp"
#include "startup_reference.hpp"
#include "settings_win32.hpp"
#include "settings_session.hpp"
#include "dialogs_win32.hpp"
#include "window_controls_win32.hpp"
using namespace copycat;
namespace {
constexpr UINT WM_TRAY=tray_callback;
constexpr UINT_PTR clipboard_timer=1, network_timer=2;
constexpr char window_class[]="CopycatReconstruction";
using namespace copycat::win32;
HWND win, list, auth, start, autohost;
std::vector<Peer> peers;
ClipboardState clipboard;
SendBatch batch;
win32::Transport transport;
bool active=false;
bool saved_visible=true;
bool ui_ready=false, list_valid=false;
bool command_busy=false, network_busy=false, closing=false;
struct BusyGuard { bool& flag; explicit BusyGuard(bool& f):flag(f){flag=true;} ~BusyGuard(){flag=false;} };
std::string config;
SettingsSession settings_session;
TrayIcon tray;
std::string local_clock(const SYSTEMTIME& time){
    char buf[128]{};
    if(GetTimeFormatA(LOCALE_USER_DEFAULT,0,&time,nullptr,buf,sizeof(buf)))return buf;
    return "?";
}
std::string timestamp_status(const char* action){
    SYSTEMTIME time{};GetLocalTime(&time);
    return machine::original_status(local_clock(time),action);
}
void diagnostic(const char* event){
#ifdef COPYCAT_DIAGNOSTICS
    if(config.empty())return;
    SYSTEMTIME time{};GetLocalTime(&time);char date[128]{};
    if(!GetDateFormatA(LOCALE_USER_DEFAULT,DATE_SHORTDATE,&time,nullptr,date,sizeof(date)))return;
    // Separate from the original installation and never record clipboard contents.
    diagnostics::append_log(true,config+".debug.log.txt",std::string(date)+" "+local_clock(time),event);
#else
    (void)event;
#endif
}

void caption(const std::string& text){ SetWindowTextA(win,("Copycat - "+text).c_str()); }
void stop_sync();
void refresh(const std::string& preserve_ip = {}){
    list_valid=false;
    if(!win32::populate_mirror_list(list,peers,preserve_ip)){
        if(active)stop_sync();EnableWindow(start,FALSE);return;
    }
    list_valid=true;EnableWindow(start,TRUE);
}
void read_checks(){ if(list_valid)win32::read_mirror_checks(list,peers); }
void status(const std::string& ip,const char* s){
    for(int i=0;i<(int)peers.size();++i) if(peers[i].ip==ip){
        peers[i].status=timestamp_status(s);
        if(list_valid)win32::display_mirror_status(list,i,peers[i].status);
    }
}
std::optional<std::string> get_clip(){return win32::read_text(win);}
bool set_clip(const std::string& text){return win32::write_text(win,text);}
void resolve(Peer& p);
bool allow_incoming(const std::string& ip){return active&&list_valid&&(Button_GetCheck(auth)!=BST_CHECKED||known(peers,ip));}
void receive_text(const std::string& ip,const std::string& text){
    if(!allow_incoming(ip)||!set_clip(text))return;
    clipboard.seed(text);read_checks();bool existed=known(peers,ip);
    if(record_received_peer(peers,ip,Button_GetCheck(auth)==BST_CHECKED)){
        if(!existed&&Button_GetCheck(autohost)==BST_CHECKED)resolve(peers.back());
        status(ip,"Received Clipboard");diagnostic("Local Clipboard set.");refresh();
    }
}
bool may_send(const std::string& ip){
    if(!active||!list_valid)return false;
    read_checks();
    return std::any_of(peers.begin(),peers.end(),[&](const Peer& p){return p.ip==ip&&p.checked;});
}
const win32::Transport::Hooks network_hooks{allow_incoming,may_send,status,diagnostic,receive_text};
void stop_sync(){
    active=false;batch.clear();transport.stop();
    SetWindowTextA(start,"Start sharing"); caption("Paused");tray.update_tip("Copycat - Paused");
}
void start_sync(){
    if(active){stop_sync();return;}
    if(!list_valid)return;
    const char* warning=Button_GetCheck(auth)==BST_CHECKED?
        "Clipboard text will be sent without encryption to checked machines and received from known IP addresses. Use only a trusted private network. Start sharing?":
        "Clipboard text will be sent without encryption, and ANY reachable machine may replace your clipboard. Use only a trusted private network. Start sharing?";
    if(MessageBoxA(win,warning,"Copycat",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)return;
    if(closing||!ui_ready)return;
    if(!transport.start()){
        stop_sync();MessageBoxA(win,"Could not listen on TCP port 9159.","Copycat",MB_ICONERROR);return;
    }
    clipboard.previous=get_clip();active=true;diagnostic("Server is listening");SetWindowTextA(start,"Stop sharing");caption("Sharing");tray.update_tip("Copycat - Sharing");
}
void timer(){
    if(!active||command_busy||network_busy||closing)return;
    BusyGuard guard(network_busy);
    // Original 0040DFA0 disables polling during a sequential send pass.
    if(transport.busy()||transport.full())return;
    read_checks();
    if(!batch.pending()){
        batch.clear();
        auto text=get_clip();if(!text || !clipboard.changed(*text) || !transport_policy::valid_payload(*text))return;
        diagnostic("Local Clipboard changed.");batch.begin(peers,std::move(*text));
    }
    if(auto peer=batch.next(peers))transport.send_to(*peer,batch.text(),network_hooks);
    if(!batch.pending())batch.clear();
}
void network_tick(){
    if(!active||command_busy||network_busy||closing)return;
    BusyGuard guard(network_busy);transport.pump(network_hooks);
}
void resolve(Peer& p){ if(auto host=legacy_reverse_lookup(p.ip))p.host=std::move(*host); }
void add_peer(){
    if(peers.size()>=1024){MessageBoxA(win,"The mirror list is full.","Copycat",MB_ICONWARNING);return;}
    auto input=win32::prompt_machine(win,peers);if(!input||closing||!ui_ready)return;
    std::string ip=std::move(*input);
    const auto address=socket_platform::resolve_ipv4(ip);
    if(!address||*address=="255.255.255.255")return;
    ip=*address;
    read_checks();if(known(peers,ip)){MessageBoxA(win,"The IP address already exists in the list.","Copycat",MB_OK);return;}
    if(peers.size()>=1024)return;Peer p{ip,"",timestamp_status(machine::added_status),false};if(Button_GetCheck(autohost)==BST_CHECKED)resolve(p);peers.push_back(p);refresh(ip);
}
LegacySettings current_settings(){
    read_checks();return {IsWindowVisible(win)!=FALSE,Button_GetCheck(auth)==BST_CHECKED,Button_GetCheck(autohost)==BST_CHECKED,peers};
}
bool save(){
    if(!ui_ready||!list_valid||!settings_session.may_save()||config.empty())return false;
    if(win32::save_settings(config,current_settings()))return true;
    diagnostic("Could not save settings.");return false;
}
void apply_settings(const LegacySettings& s){
    saved_visible=s.visible;peers=s.peers;Button_SetCheck(auth,s.auth?BST_CHECKED:BST_UNCHECKED);Button_SetCheck(autohost,s.auto_host?BST_CHECKED:BST_UNCHECKED);
}
void load(){
    if(config.empty()){
        settings_session.startup_result(false);
        MessageBoxA(win,"No local application data directory is available. Settings will not be saved automatically.","Copycat",MB_ICONWARNING);return;
    }
    LegacySettings s;
    const auto result=win32::load_settings(config,s,true);
    settings_session.startup_result(result==SettingsLoad::loaded||result==SettingsLoad::missing);
    if(result==SettingsLoad::loaded)apply_settings(s);
    else if(result!=SettingsLoad::missing)MessageBoxA(win,"Existing settings could not be read. They will not be overwritten automatically. Import a valid settings file to replace them.","Copycat",MB_ICONWARNING);
}
UINT command_for(FormAction action){
    switch(action){case FormAction::show_hide:return ID_SHOW;case FormAction::authorization:return ID_AUTH;
    case FormAction::about:return ID_ABOUT;case FormAction::exit:return ID_EXIT;
    case FormAction::hostname:return ID_HOST;case FormAction::remove:return ID_REMOVE;default:return 0;}
}
template<size_t N> void popup(const std::array<MenuEntry,N>& entries,POINT p,bool have_selection){
    HMENU menu=CreatePopupMenu();if(!menu)return;
    for(const auto& e:entries){
        if(e.action==FormAction::separator){AppendMenuA(menu,MF_SEPARATOR,0,nullptr);continue;}
        UINT flags=MF_STRING;
        if(e.action==FormAction::authorization && diagnostics::menu_checked(static_cast<std::int16_t>(Button_GetCheck(auth))))flags|=MF_CHECKED;
        if((e.action==FormAction::hostname||e.action==FormAction::remove)&&!have_selection)flags|=MF_GRAYED;
        AppendMenuA(menu,flags,command_for(e.action),e.caption);
    }
    SetForegroundWindow(win);
    UINT selected;
    {BusyGuard guard(command_busy);selected=TrackPopupMenu(menu,TPM_RIGHTBUTTON|TPM_RETURNCMD|TPM_NONOTIFY,p.x,p.y,0,win,nullptr);}
    DestroyMenu(menu);PostMessageA(win,WM_NULL,0,0);
    if(selected&&!closing)SendMessageA(win,WM_COMMAND,MAKEWPARAM(selected,0),0);
}
void legacy_dialog(bool exporting){
    const auto filename=win32::prompt_settings_path(win,exporting);if(!filename||closing||!ui_ready)return;
    if(exporting){
        if(!list_valid||!win32::save_settings(*filename,current_settings()))MessageBoxA(win,"Could not export settings.","Copycat",MB_ICONERROR);
    }else{
        LegacySettings s;
        if(win32::load_settings(*filename,s,false)!=SettingsLoad::loaded){MessageBoxA(win,"Invalid or unsupported legacy settings file.","Copycat",MB_ICONERROR);return;}
        if(MessageBoxA(win,"Replace the mirror list and settings with those in this file? Sharing will stop. Review the imported peers before restarting.","Copycat",MB_YESNO|MB_ICONWARNING)!=IDYES)return;
        if(closing||!ui_ready)return;
        stop_sync();apply_settings(s);refresh();settings_session.confirmed_import();
        if(!save())MessageBoxA(win,"Settings were imported but could not be saved. Export them to a writable location before closing.","Copycat",MB_ICONWARNING);
    }
}
void finish_window(HWND h){
    if(closing)return;
    closing=true;
    save();stop_sync();tray.remove();
    KillTimer(h,clipboard_timer);KillTimer(h,network_timer);
    DestroyWindow(h);
}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(tray.is_taskbar_created(m)){if(!tray.recreate() && !IsWindowVisible(h))ShowWindow(h,SW_RESTORE);return 0;}
    switch(m){case WM_CREATE:{win=h;
        WindowControls controls;
        if(!win32::create_window_controls(h,controls))return -1;
        list=controls.list;auth=controls.auth;start=controls.start;autohost=controls.autohost;
        load();refresh();if(!SetTimer(h,clipboard_timer,clipboard_poll_ms,nullptr))return -1;
        if(!SetTimer(h,network_timer,transport_policy::pump_ms,nullptr)){KillTimer(h,clipboard_timer);return -1;}
        ui_ready=true;
        HICON icon=LoadIconA(GetModuleHandleA(nullptr),MAKEINTRESOURCEA(101));if(!icon)icon=LoadIcon(nullptr,IDI_APPLICATION);
        tray.initialize(h,icon,"Copycat - Paused");return 0;}
    case WM_COMMAND:{if(command_busy||network_busy||closing||!ui_ready)return 0;BusyGuard guard(command_busy);switch(LOWORD(w)){
        case ID_AUTH:{
            const bool checked=l?Button_GetCheck(auth)==BST_CHECKED:Button_GetCheck(auth)!=BST_CHECKED;
            if(!checked&&active){
                Button_SetCheck(auth,BST_CHECKED);
                if(MessageBoxA(h,"Allow clipboard updates from any reachable IP address?","Copycat",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES||closing)break;
            }
            Button_SetCheck(auth,checked?BST_CHECKED:BST_UNCHECKED);break;}

        case ID_ADD:add_peer();break;
        case ID_REMOVE:{if(!list_valid)break;read_checks();int i=win32::selected_mirror(list);if(machine::remove_selected(peers,i))refresh();break;}
        case ID_HOST:{if(!list_valid)break;read_checks();auto i=machine::selected_index(peers,win32::selected_mirror(list));if(i){auto& p=peers[*i];std::string ip=p.ip;status(ip,machine::query_status);UpdateWindow(list);resolve(p);p.status=timestamp_status(machine::ready_status);refresh(ip);}break;}
        case ID_START:start_sync();break;
        case ID_IMPORT:legacy_dialog(false);break;
        case ID_EXPORT:legacy_dialog(true);break;
        case ID_ABOUT:MessageBoxA(h,(machine::about_text()+"\r\n\r\nNative C++ behavioral reconstruction").c_str(),"About Copycat",MB_OK|MB_ICONINFORMATION);break;
        case ID_EXIT:finish_window(h);break;case ID_SHOW:ShowWindow(h,toggle_visibility_action(IsWindowVisible(h)!=FALSE)==VisibilityAction::hide&&tray.present()?SW_HIDE:SW_RESTORE);break;
    }return 0;}
    case WM_NOTIFY:{
        const auto* hdr=reinterpret_cast<const NMHDR*>(l);
        if(hdr && hdr->hwndFrom==list && hdr->code==LVN_KEYDOWN){
            const auto* event=reinterpret_cast<const NMLVKEYDOWN*>(l);
            if(machine::delete_key(event->wVKey)){
                SendMessageA(h,WM_COMMAND,MAKEWPARAM(ID_REMOVE,0),0);return 0;
            }
        }
        break;
    }
    case WM_CONTEXTMENU:if(!command_busy&&!network_busy&&!closing&&reinterpret_cast<HWND>(w)==list){
        POINT p=win32::mirror_menu_position(list,l);
        popup(mirror_menu,p,win32::selected_mirror(list)>=0);return 0;
    }break;
    case WM_TIMER:if(w==clipboard_timer)timer();else if(w==network_timer)network_tick();return 0;
    case WM_TRAY:{
        if(w!=0||command_busy||network_busy||closing||!ui_ready)return 0;
        auto mouse=decode_tray_message(static_cast<unsigned>(l));
        if(mouse.event==TrayEvent::double_click && mouse.button==1){
            if(toggle_visibility_action(IsWindowVisible(h)!=FALSE)==VisibilityAction::hide&&tray.present())ShowWindow(h,SW_HIDE);
            else {ShowWindow(h,SW_RESTORE);SetForegroundWindow(h);}
        }else if(mouse.event==TrayEvent::up && mouse.button==2){
            POINT p;if(!GetCursorPos(&p))return 0;
            popup(tray_menu,p,true);
        }return 0;}
    case WM_SIZE:if(w==SIZE_MINIMIZED&&tray.present())ShowWindow(h,SW_HIDE);return 0;
    case WM_CLOSE:if(command_busy||closing)return 0;if(hide_on_close(false,tray.present())){ShowWindow(h,SW_HIDE);save();}else finish_window(h);return 0;
    case WM_QUERYENDSESSION:return TRUE;
    case WM_ENDSESSION:if(w)finish_window(h);return 0;
    case WM_DESTROY:
        if(ui_ready&&!closing){closing=true;save();stop_sync();tray.remove();}
        KillTimer(h,clipboard_timer);KillTimer(h,network_timer);ui_ready=false;
        PostQuitMessage(0);return 0;
    }return DefWindowProcA(h,m,w,l);
}
}
int WINAPI WinMain(HINSTANCE inst,HINSTANCE,LPSTR command,int show){
    // The original uninstall branch is recovered as a reference operation plan.
    // Do not delete the original program's files or machine-wide registry data.
    if(startup::uninstall_requested(command?command:"")){
        MessageBoxA(nullptr,"This reconstruction is portable. Close it and remove its files manually if desired. The original Copycat installation and settings have not been changed.","Copycat",MB_OK|MB_ICONINFORMATION);
        return 0;
    }
    HANDLE mutex=CreateMutexA(nullptr,FALSE,"CopycatReconstruction.SingleInstance");
    if(!mutex)return 1;
    const bool duplicate=GetLastError()==ERROR_ALREADY_EXISTS;
    if(startup::choose_route(duplicate,false)==startup::Route::duplicate){
        // Original uses FindWindowA -> ShowWindow(SW_SHOWNORMAL) ->
        // SetForegroundWindow. Use the reconstruction's class, not its variable
        // title, and briefly tolerate a first instance still creating its window.
        HWND previous=nullptr;
        for(int i=0;i<20 && !previous;++i){previous=FindWindowA(window_class,nullptr);if(!previous)Sleep(50);}
        if(previous){ShowWindowAsync(previous,SW_RESTORE);SetForegroundWindow(previous);}
        CloseHandle(mutex);return previous?0:1;
    }
    WSADATA wsa{};if(WSAStartup(MAKEWORD(2,2),&wsa)){CloseHandle(mutex);return 1;}
    config=win32::configuration_path();
    INITCOMMONCONTROLSEX cc{sizeof(cc),ICC_LISTVIEW_CLASSES};if(!InitCommonControlsEx(&cc)){WSACleanup();CloseHandle(mutex);return 1;}
    WNDCLASSA wc{};wc.lpfnWndProc=proc;wc.hInstance=inst;wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hIcon=LoadIconA(inst,MAKEINTRESOURCEA(101));wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);wc.lpszClassName=window_class;if(!RegisterClassA(&wc)){WSACleanup();CloseHandle(mutex);return 1;}
    constexpr DWORD window_style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
    RECT frame{0,0,layout::native_client_width,layout::native_client_height};
    if(!AdjustWindowRectEx(&frame,window_style,FALSE,0)){WSACleanup();CloseHandle(mutex);return 1;}
    HWND h=CreateWindowA(wc.lpszClassName,"Copycat - Paused",window_style,CW_USEDEFAULT,CW_USEDEFAULT,frame.right-frame.left,frame.bottom-frame.top,nullptr,nullptr,inst,nullptr);if(!h){WSACleanup();CloseHandle(mutex);return 1;}
    ShowWindow(h,(!saved_visible && tray.present())?SW_HIDE:(!tray.present()&&show==SW_HIDE?SW_SHOWNORMAL:show));MSG msg{};BOOL received;while((received=GetMessageA(&msg,nullptr,0,0))>0){if(msg.message>=WM_KEYFIRST && msg.message<=WM_KEYLAST && IsDialogMessageA(h,&msg))continue;TranslateMessage(&msg);DispatchMessageA(&msg);}if(IsWindow(h))finish_window(h);transport.stop();WSACleanup();CloseHandle(mutex);return received==-1?1:(int)msg.wParam;
}
