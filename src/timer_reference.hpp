#pragma once
#include "form_state_reference.hpp"
namespace recovered {
// 0040DFA0..0040EF69. Semantic lift: adapter method names inferred from
// dispatch IDs and corroborating event handlers. This is a reference, not
// the production GUI implementation. DoEvents-style waits are intentionally
// represented here to preserve original control flow; GUI uses async events.
using TimerFormState = FormState;
constexpr int socket_closed=0, socket_error=9;
inline bool timer_wait_done(int state){return state==socket_closed || state==socket_error;}
inline bool timer_send_failed(int state,bool send_ok){return state==socket_error || !send_ok;}
template<class Adapter>
void clipboard_timer(TimerFormState& f,Adapter& a){
    // 0040E145 compares GetText; 0040E2B3 stores a second GetText.
    if(a.GetText()==f.clipboard)return;
    f.clipboard=a.GetText();
    a.EnableTimer(false); // 0040E303
    if(f.debug)a.Log(L"Local Clipboard changed.");
    const auto count=a.PeerCount(); // original 1-based VB ListItems
    for(int i=1;i<=count;++i){
        if(!a.PeerChecked(i))continue; // 0040E577
        if(a.State()!=socket_closed){
            a.Close(); // 0040E68E
            do {a.DoEvents();if(f.stopping)return;}while(a.State()!=socket_closed);
        }
        f.send_ok=true; // 0040E73B; Error event clears this word
        a.Connect(a.PeerIP(i)); // 0040E818 key, 0040E89E dispatch 0x40
        if(f.debug)a.Log(L"Attempting Connection");
        do {a.DoEvents();if(f.stopping)return;}while(!timer_wait_done(a.State()));
        if(timer_send_failed(a.State(),f.send_ok)){
            a.Status(i,L"Send Error");
            if(f.debug)a.Log(L"Couldn't Send Clipboard");
        }else{
            a.Status(i,L"Sent Clipboard");
            if(f.debug)a.Log(L"Sent Clipboard");
        }
        a.Close(); // 0040EECA
    }
    a.EnableTimer(true); // 0040EF1F
}
}
