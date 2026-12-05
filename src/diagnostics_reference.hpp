#pragma once
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <cstdint>
namespace copycat::diagnostics {
// Form_Load 004087D5 initializes the original debug word to zero.
inline constexpr bool original_debug_default=false;
inline constexpr char original_log_name[]="debug.log.txt";
// 0040B2A0: FreeFile, Open For Append, Print #, Close #.
// The caller supplies the locale-dependent VB Now representation.
inline std::string log_line(std::string_view date_time,std::string_view message) {
    return std::string(date_time)+"\t"+std::string(message)+"\r\n";
}
// Native implementation: logging is disabled by default, errors are nonfatal.
// Use only fixed diagnostic messages; never pass clipboard payloads.
inline bool append_log(bool enabled,const std::filesystem::path& path,
                       std::string_view date_time,std::string_view message) {
    if(!enabled)return true;
    std::ofstream f(path,std::ios::binary|std::ios::app);
    if(!f)return false;
    f<<log_line(date_time,message);
    f.close();return static_cast<bool>(f);
}
// 00406A7E: any nonzero VB checkbox value becomes VARIANT_TRUE (-1).
constexpr std::int16_t menu_checked(std::int16_t checkbox_value) {
    return checkbox_value!=0 ? -1 : 0;
}
// 00407EAB..00407F57: invert the menu's VB Boolean, then map to 0/1.
struct Authorization { std::int16_t menu; std::int16_t checkbox; };
constexpr Authorization toggle_menu(std::int16_t checked) {
    return checked ? Authorization{0,0} : Authorization{-1,1};
}
}
