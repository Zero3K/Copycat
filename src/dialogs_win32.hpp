#pragma once
#include "win32_ansi.hpp"
#include "core.hpp"
namespace copycat::win32 {
std::optional<std::string> prompt_machine(HWND owner,const std::vector<Peer>& peers);
std::optional<std::string> prompt_settings_path(HWND owner,bool exporting);
}
