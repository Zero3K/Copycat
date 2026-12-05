#pragma once
#include <string>
#include <string_view>
#include <array>
#include <optional>
namespace copycat::startup {
// Form_Load 00408760..0040B29F; Form_Unload 0040B580 onward.
// Semantic reference, not an execution of the original registry mutations.
inline constexpr std::string_view uninstall_token="uninstall";
inline constexpr std::string_view duplicate_caption="multiinst";
inline constexpr std::string_view vendor_prefix="SOFTWARE\\r2studios\\";
inline constexpr std::string_view run_key="SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Run";
inline constexpr unsigned long machine_root=0x80000002UL;
inline constexpr unsigned original_port=9159;
enum class Route { normal, duplicate, uninstall };
// Ordinal 518 is rtcLowerCaseVar: compare lowercased Command$ to uninstall.
// Native UI uses ASCII case folding, without prefixes or additional arguments.
// VB locale-specific folding is not emulated.
inline bool uninstall_requested(std::string_view command) {
    if(command.size()!=uninstall_token.size())return false;
    for(size_t i=0;i<command.size();++i){
        char c=command[i];if(c>='A'&&c<='Z')c=char(c-'A'+'a');
        if(c!=uninstall_token[i])return false;
    }
    return true;
}
inline Route choose_route(bool previous_instance, bool uninstall) {
    // 00408918..004089DB: previous && command != uninstall.
    return uninstall?Route::uninstall:(previous_instance?Route::duplicate:Route::normal);
}
inline std::string directory_prefix(std::string_view directory){
    std::string out(directory);if(out.empty()||out.back()!='\\')out+='\\';return out;
}
inline std::string application_key(std::string_view app){return std::string(vendor_prefix)+std::string(app);}
inline std::string executable_path(std::string_view directory,std::string_view exe_name){return directory_prefix(directory)+std::string(exe_name)+".exe";}
inline std::string settings_path(std::string_view directory){return directory_prefix(directory)+"settings.dat";}
inline std::string version_string(unsigned major,unsigned minor,unsigned revision){return std::to_string(major)+"."+std::to_string(minor)+"."+std::to_string(revision);}
enum class Operation { write_value, delete_value, delete_key, delete_file, read_value };
struct RegistryStep { Operation operation; std::string key, name, data; };
// 0040941F / 0040991E. Empty name denotes the default value.
inline std::array<RegistryStep,2> update_metadata(std::string_view app,std::string_view dir,std::string_view exe,unsigned major,unsigned minor,unsigned revision){
    auto key=application_key(app);
    return {{{Operation::write_value,key,"",executable_path(dir,exe)},
             {Operation::write_value,key,"Version",version_string(major,minor,revision)}}};
}
// 00409B6F / 00409CD0 / 00409E1F / 00409E70. Data only; never
// automatically applied. Original error suppression may hide failed deletes.
inline std::array<RegistryStep,4> uninstall_plan(std::string_view app,std::string_view dir){
    auto key=application_key(app);
    return {{{Operation::delete_value,key,"",""},{Operation::delete_value,key,"Version",""},
             {Operation::delete_key,key,"",""},{Operation::delete_file,settings_path(dir),"",""}}};
}
inline RegistryStep read_autostart(std::string_view app){return {Operation::read_value,application_key(app),"AutoStart",""};}
inline RegistryStep save_autostart(std::string_view app,bool enabled){return {Operation::write_value,application_key(app),"AutoStart",enabled?"1":"0"};}
// Data-only HKLM Run operation. The recovered quoted command builder is
// original_run_command() in lifecycle_reference.hpp.
inline RegistryStep run_entry(std::string_view value_name,bool enabled,std::string_view command){
    return {enabled?Operation::write_value:Operation::delete_value,std::string(run_key),std::string(value_name),enabled?std::string(command):std::string()};
}
}
