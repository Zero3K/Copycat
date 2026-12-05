#pragma once
#include <windows.h>
#include <shellapi.h>
#include "tray_reference.hpp"
#include "tray_properties_reference.hpp"
#include "tray_window_reference.hpp"
namespace copycat {
// Use main window as callback owner instead of the original hidden helper.
class TrayIcon {
    NOTIFYICONDATAA data_{};
    TrayLifecycle lifecycle_;
    UINT taskbar_created_=0;
    void set_tip(const char* tip) {
        const auto value=native_tray_tip(tip ? tip : "");
        std::copy(value.begin(),value.end(),data_.szTip);
    }
    bool notify(unsigned op) {return Shell_NotifyIconA(op,&data_)!=FALSE;}
public:
    TrayIcon()=default;
    TrayIcon(const TrayIcon&)=delete;
    TrayIcon& operator=(const TrayIcon&)=delete;
    ~TrayIcon(){remove();}
    bool initialize(HWND owner,HICON icon,const char* tip) {
        remove();
        data_={};data_.cbSize=NOTIFYICONDATAA_V1_SIZE;
        data_.hWnd=owner;data_.uID=0;
        data_.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;
        data_.uCallbackMessage=tray_callback;data_.hIcon=icon;
        set_tip(tip);
        taskbar_created_=RegisterWindowMessageA("TaskbarCreated");
        return lifecycle_.add([this](unsigned op){return notify(op);});
    }
    bool is_taskbar_created(UINT msg) const {return tray_window_action(msg, taskbar_created_)==TrayWindowAction::recreate_icon;}
    bool recreate(){return lifecycle_.recreate([this](unsigned op){return notify(op);});}
    bool present() const{return lifecycle_.present();}
    bool update_tip(const char* tip){set_tip(tip);return lifecycle_.modify([this](unsigned op){return notify(op);});}
    void remove(){lifecycle_.remove([this](unsigned op){return notify(op);});}
};
}
