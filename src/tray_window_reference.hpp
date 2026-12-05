#pragma once
#include <cstdint>
#include "tray_reference.hpp"

namespace copycat {
// Semantic lift of modintray::WndProc (0040FE40) and the registration
// helper (0040FFB0). Only the message routing is reconstructed, not the
// unsafe VB6 object-pointer conversion or HRESULT unwinding machinery.
enum class TrayWindowAction { none, process_message, recreate_icon };
constexpr TrayWindowAction tray_window_action(std::uint32_t message,
                                              std::uint32_t taskbar_created) noexcept {
    if (message == tray_callback) return TrayWindowAction::process_message;
    // The original compares even when registration failed (ID zero).
    // Deliberately exclude zero in the reconstruction: WM_NULL is not a
    // taskbar notification and a registration failure should not route it.
    if (taskbar_created && message == taskbar_created)
        return TrayWindowAction::recreate_icon;
    return TrayWindowAction::none;
}

class OriginalTrayWindowReference {
    bool registered_ = false;
    std::uint32_t taskbar_created_ = 0;
public:
    bool attempted_registration() const noexcept { return registered_; }
    std::uint32_t taskbar_message() const noexcept { return taskbar_created_; }

    // Each callback is a safe substitute for a recovered native/COM operation.
    // DefWindowProcA is called after either successful special-message route,
    // and its result is returned. Failure/exception semantics are not modeled.
    template<class Register, class Process, class Recreate, class Default>
    auto dispatch(std::uint32_t message, std::uintptr_t wparam, std::intptr_t lparam,
                  Register&& register_message, Process&& process_message,
                  Recreate&& recreate_icon, Default&& default_proc) {
        if (!registered_) {
            registered_ = true; // original sets the flag before the API call
            taskbar_created_ = register_message("TaskbarCreated");
        }
        // Match the original zero-ID comparison in this isolated reference.
        if (message == tray_callback) process_message(wparam, lparam);
        else if (message == taskbar_created_) recreate_icon();
        return default_proc(message, wparam, lparam);
    }
};
}
