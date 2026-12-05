#pragma once
#include "core.hpp"
#include <cstring>
#include <string_view>
namespace copycat {
// Decode a CF_TEXT buffer without scanning beyond the maximum supported text
// length plus its terminator. GlobalSize can exceed the logical string length.
inline std::optional<std::string> decode_clipboard_text(const char* data, size_t bytes) {
    if(!data || !bytes)return std::nullopt;
    const auto scan=std::min(bytes,max_text+1);
    const auto* end=static_cast<const char*>(std::memchr(data,0,scan));
    if(!end)return std::nullopt;
    return std::string(data,end);
}
inline bool writable_clipboard_text(std::string_view text) noexcept {
    return text.size()<=max_text && text.find('\0')==std::string_view::npos;
}
}
