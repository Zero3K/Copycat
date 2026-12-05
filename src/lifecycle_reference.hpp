#pragma once
#include "form_state_reference.hpp"
#include <cstdint>
#include <vector>
namespace recovered {
// Side-effect-free FormLoad/FormUnload trace. The operation order is lifted
// from native call sites; no original registry entries or files are modified.
using copycat::startup::Route;
using copycat::startup::RegistryStep;
enum class StartupAction { restore_previous, write_metadata, uninstall_cleanup,
    initialize_tray, set_server_port, set_client_port, listen,
    open_settings_append, close_settings, read_settings, read_autostart };
inline std::vector<StartupAction> original_startup_actions(Route route) {
    using A=StartupAction;
    if(route==Route::duplicate)return {A::restore_previous};
    // 40941F, 40991E precede the uninstall test at 409A2D.
    if(route==Route::uninstall)return {A::write_metadata,A::uninstall_cleanup};
    return {A::write_metadata,A::initialize_tray,A::set_server_port,A::set_client_port,
        A::listen,A::open_settings_append,A::close_settings,A::read_settings,A::read_autostart};
}
// 40BC6F/40BCEC supply Chr$(34); 40BD0D supplies .exe;
// 40BD2E..40BD5D concatenate five operands in this order.
inline std::string original_run_command(std::string_view dir,std::string_view exe) {
    return '"'+copycat::startup::executable_path(dir,exe)+'"';
}
// 40BB22 converts the raw checkbox Integer to a string. 40BBE2 tests == 1,
// not != 0. In particular the indeterminate state (2) removes the Run entry.
inline std::vector<RegistryStep> original_unload_registry_plan(const FormState& state,
    std::string_view app_key_suffix,std::string_view run_value_name,
    std::string_view dir,std::string_view exe,std::int16_t checkbox) {
    using namespace copycat::startup;
    if(!original_unload_persists(state))return {};
    return {{Operation::write_value,application_key(app_key_suffix),"AutoStart",std::to_string(checkbox)},
        run_entry(run_value_name,checkbox==1,original_run_command(dir,exe))};
}
}
