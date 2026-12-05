#pragma once
#include "win32_ansi.hpp"
namespace copycat::win32 {
enum ControlId { ID_ADD=101, ID_REMOVE, ID_AUTH, ID_START, ID_LIST, ID_HOST, ID_AUTOHOST, ID_EXIT, ID_SHOW, ID_ABOUT, ID_IMPORT, ID_EXPORT };
struct WindowControls {HWND list=nullptr, auth=nullptr, start=nullptr, autohost=nullptr;};
bool create_window_controls(HWND parent,WindowControls& out);
}
