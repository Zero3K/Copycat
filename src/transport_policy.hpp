#pragma once
#include "core.hpp"
#include <cstdint>
#include <string_view>
namespace copycat::transport_policy {
// Native bounds, not claimed original VB6 constants.
constexpr bool expired(std::uint32_t now,std::uint32_t born) noexcept {
    return static_cast<std::uint32_t>(now-born)>15000;
}
constexpr bool full(size_t n) noexcept {return n>=64;}
constexpr bool incoming_full(size_t n,bool outgoing) noexcept {return n>=(outgoing?64u:63u);}
constexpr size_t io_budget=64*1024;
constexpr unsigned accept_budget=8;
constexpr unsigned pump_ms=50;
inline bool valid_payload(std::string_view text) noexcept {
    return !text.empty() && text.size()<=max_text && text.find('\0')==std::string_view::npos;
}
}
