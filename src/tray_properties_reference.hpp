#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
namespace copycat {
// Original x86 clsInTray +54: hIcon; +58: 64-byte fixed-length tip.
// These are value semantics, not a packed VB object layout or a COM object.
struct TrayPropertiesReference {
    std::uint32_t icon=0;
    std::array<char,64> tip{};
    std::uint32_t get_icon() const noexcept {return icon;} // 40F280
    void set_icon(std::uint32_t v) noexcept {icon=v;} // 40F2F0
    std::string get_tip_fixed() const {return {tip.data(),tip.size()};} // 40F350
    void set_tip(std::string_view text) noexcept { // 40F3E0
        // Model StrCat(text, Chr$(0)) + LsetFixstr; ANSI bytes only.
        // The VB fixed-string conversion and padding are inferred, not runtime-tested.
        tip.fill(' ');
        const auto count=(std::min)(text.size(),tip.size());
        std::copy_n(text.begin(),count,tip.begin());
        if(count<tip.size())tip[count]='\0';
    }
};
// Native adapter intentionally uses a terminated tooltip with no space padding.
inline std::array<char,64> native_tray_tip(std::string_view text) noexcept {
    std::array<char,64> result{};
    const auto end=text.find('\0');
    const auto count=(std::min)({text.size(),end,result.size()-1});
    std::copy_n(text.begin(),count,result.begin());
    return result;
}
}
