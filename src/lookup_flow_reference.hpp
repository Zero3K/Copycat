#pragma once
#include <cstdint>
#include <optional>
#include <string>
namespace copycat {
// 4101A0: original control flow; no Windows calls or DNS in this model.
enum class LookupOutcome { startup_failed, invalid_address, no_name, found };
struct LookupPlan {
    LookupOutcome outcome;
    bool lookup_called;
    bool cleanup_called;
    bool invalid_address_message;
    bool cleanup_warning;
};
constexpr LookupPlan original_lookup_plan(bool startup_ok, std::uint32_t address,
    bool host_returned, int name_length, int cleanup_result) noexcept {
    if(!startup_ok) return {LookupOutcome::startup_failed,false,false,false,false};
    if(address==0xffffffffu) return {LookupOutcome::invalid_address,false,false,true,false};
    return {host_returned && name_length>0 ? LookupOutcome::found : LookupOutcome::no_name,
        true,true,false,cleanup_result!=0};
}
inline constexpr char original_invalid_ip_message[]="String passed is an invalid IP.";
inline constexpr char original_cleanup_message[]="Windows Sockets error occurred in Cleanup.";
// Form handler 4083CE..4083E6 unconditionally assigns lookup result to Text.
// Model BSTR empty on normal failure, not the production UI's retain-old-name policy.
inline std::string original_hostname_display(const std::optional<std::string>& result) {
    return result.value_or(std::string{});
}
}
