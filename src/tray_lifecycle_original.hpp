#pragma once
#include <array>
#include <cstdint>
#include <string_view>
namespace recovered {
// Original NOTIFYICONDATAA layout on x86 (not a native pointer-bearing type).
struct TrayRecord32 {
    std::uint32_t size=88, owner=0, id=0, flags=7, callback=0x405, icon=0;
    std::array<char,64> tip{};
};
static_assert(sizeof(TrayRecord32)==88);
inline constexpr std::string_view original_tray_class="VB InTray Class";
inline constexpr std::string_view original_tray_title="VB InTray Hidden Window";
inline constexpr int original_tray_width=100, original_tray_height=100;
inline constexpr int original_user_data_index=-21;
// Semantic state: the original also stores a raw COM pointer in the window.
// Native production deliberately uses its main window instead.
inline TrayRecord32 original_tray_record(std::uint32_t hwnd) noexcept {
    TrayRecord32 r; r.owner=hwnd; return r;
}
enum class TrayTeardown { close_helper, remove_icon, unregister_class };
// 40FBA3 SendMessageA(WM_CLOSE), then test +D8 and invoke RemoveIcon,
// then 40FC55 UnregisterClassA. Use a callback instead of owning a real HWND.
template<class Perform> void original_tray_teardown(bool desired,Perform perform) {
    perform(TrayTeardown::close_helper);
    if(desired)perform(TrayTeardown::remove_icon);
    perform(TrayTeardown::unregister_class);
}
}
