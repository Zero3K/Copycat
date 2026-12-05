#pragma once
#include <windows.h>
#include <optional>
#include <string>
namespace copycat::win32 {
// Native CF_TEXT adaptation, not a binary-compatible VB6 clipboard object.
// Empty string = readable clipboard without text; nullopt = read failure.
std::optional<std::string> read_text(HWND owner);
bool write_text(HWND owner, const std::string& text);
}
