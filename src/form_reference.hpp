#pragma once
#include <array>
namespace copycat {
// Form resource, file offsets 0x2745..0x2749, 0x2a11..0x2b79.
inline constexpr unsigned clipboard_poll_ms=1000;
enum class FormAction { show_hide, authorization, separator, about, exit, hostname, remove };
struct MenuEntry { FormAction action; const char* caption; };
inline constexpr std::array<MenuEntry,6> tray_menu{{
    {FormAction::show_hide,"Show/Hide"}, {FormAction::authorization,"Receive clipboards on list"},
    {FormAction::separator,"-"}, {FormAction::about,"&About"},
    {FormAction::separator,"-"}, {FormAction::exit,"E&xit"}
}};
inline constexpr std::array<MenuEntry,3> mirror_menu{{
    {FormAction::hostname,"&Get Host Name"}, {FormAction::separator,"-"},
    {FormAction::remove,"&Remove Selected"}
}};
// Form QueryUnload (0040B3E0): user close hides unless explicit exit.
// Keep a window accessible when tray registration failed (new safeguard).
constexpr bool hide_on_close(bool explicit_exit, bool tray_available) {
    return !explicit_exit && tray_available;
}
}

namespace copycat {
// 00408650 and 0040EFE0: both handlers use Visible to select Hide/Show.
enum class VisibilityAction { hide, show };
constexpr VisibilityAction toggle_visibility_action(bool visible) noexcept {
    return visible ? VisibilityAction::hide : VisibilityAction::show;
}
// Form_QueryUnload, 0040B42A..0040B540: successful paths, without COM
// lifetime internals. Cancel is ByRef and is only written on the hide path.
// Explicit-exit flag is the original word at this+0x3e; unload mode zero
// denotes closing via the form control menu. Tray existence is separate.
struct QueryUnloadPlan {
    bool cancel_and_hide;
    bool remove_tray;
    bool clear_tray;
};
constexpr QueryUnloadPlan original_query_unload(int unload_mode,
        bool explicit_exit, bool has_tray) noexcept {
    if (unload_mode==0 && !explicit_exit) return {true,false,false};
    return {false,has_tray,has_tray};
}
template<class Hide, class Remove, class Clear>
void apply_original_query_unload(int unload_mode, bool explicit_exit,
        bool has_tray, short& cancel, Hide hide, Remove remove, Clear clear) {
    const auto plan=original_query_unload(unload_mode,explicit_exit,has_tray);
    if (plan.cancel_and_hide) {cancel=1;hide();return;}
    if (plan.remove_tray) remove();
    if (plan.clear_tray) clear();
}
}
