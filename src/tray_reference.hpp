#pragma once
#include <cstdint>
namespace copycat {
// Semantic lift of clsInTray::ProcessMessage, 0040F910.
constexpr unsigned tray_callback = 0x405;
// Original __vbaRaiseEvent indices (not COM DISPIDs), verified against
// the ten-entry jump table at 0040FB1C. Zero denotes no event.
enum class TrayEvent : unsigned { none=0, move=1, up=2, down=3, double_click=4 };
struct TrayMouse { TrayEvent event; unsigned button; };
constexpr TrayMouse decode_tray_message(unsigned message) noexcept {
    if(message==0x200) return {TrayEvent::move,0};
    if(message<0x201 || message>0x209) return {TrayEvent::none,0};
    constexpr TrayEvent events[]={TrayEvent::down,TrayEvent::up,TrayEvent::double_click};
    const unsigned index=message-0x201;
    return {events[index%3],1u<<(index/3)};
}
constexpr unsigned original_tray_event_index(TrayEvent event) noexcept {
    return static_cast<unsigned>(event);
}
// Reference adapter for clsInTray::ProcessMessage: Move has no button argument;
// other events carry one VB Integer argument by reference. The callback
// receives a value instead of reproducing VB's unsafe raw object machinery.
template<class Raise>
void raise_original_tray_event(unsigned message, Raise&& raise) {
    const auto decoded=decode_tray_message(message);
    if(decoded.event!=TrayEvent::none)
        raise(original_tray_event_index(decoded.event),decoded.event!=TrayEvent::move,
              static_cast<std::int16_t>(decoded.button));
}
// Original keeps a desired-icon flag at +D8. Track shell success separately.
// The adapter accepts the numeric NIM_ADD/MODIFY/DELETE commands.
class TrayLifecycle {
    bool desired_=false, present_=false;
public:
    bool desired() const noexcept { return desired_; }
    bool present() const noexcept { return present_; }
    template<class Notify> bool add(Notify&& notify) {
        desired_=true;
        if(!present_)present_=notify(0);
        return present_;
    }
    template<class Notify> bool modify(Notify&& notify) {
        return present_ && notify(1);
    }
    template<class Notify> void remove(Notify&& notify) {
        if(desired_ || present_)notify(2);
        desired_=present_=false;
    }
    template<class Notify> bool recreate(Notify&& notify) {
        present_=false;
        return desired_ && add(notify);
    }
};
}
