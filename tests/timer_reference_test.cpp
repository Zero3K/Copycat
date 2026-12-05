#include "timer_reference.hpp"
#include <cassert>
#include <vector>
#include <utility>
using namespace recovered;
struct Mock {
    TimerFormState& f;
    std::u16string text=u"new";
    std::vector<std::wstring> attempted, statuses;
    std::vector<bool> enables;
    int state=0, pumps=0;
    bool cancel=false;
    explicit Mock(TimerFormState& state_ref):f(state_ref){}
    std::u16string GetText(){return text;}
    void EnableTimer(bool b){enables.push_back(b);}
    void Log(const wchar_t*){}
    int PeerCount(){return 3;}
    bool PeerChecked(int i){return i!=2;}
    std::wstring PeerIP(int i){return std::to_wstring(i);}
    int State(){return state;}
    void Close(){state=0;}
    void Connect(std::wstring ip){attempted.push_back(ip);state=6;}
    void DoEvents(){++pumps;if(cancel){f.stopping=true;return;}if(state==6){state=attempted.back()==L"3"?9:0;}}
    void Status(int i,const wchar_t* s){statuses.push_back(std::to_wstring(i)+L":"+s);}
};
int main(){
    TimerFormState f;f.clipboard=u"old";Mock m{f};clipboard_timer(f,m);
    assert((m.attempted==std::vector<std::wstring>{L"1",L"3"}));
    assert((m.statuses==std::vector<std::wstring>{L"1:Sent Clipboard",L"3:Send Error"}));
    assert((m.enables==std::vector<bool>{false,true}));
    assert(f.clipboard==u"new");clipboard_timer(f,m);assert(m.attempted.size()==2);
    assert(timer_send_failed(0,false));assert(!timer_send_failed(0,true));
    TimerFormState cancelled;Mock c{cancelled};c.cancel=true;clipboard_timer(cancelled,c);
    assert(c.attempted.size()==1 && c.statuses.empty() && cancelled.stopping);
    assert((c.enables==std::vector<bool>{false}));
}
