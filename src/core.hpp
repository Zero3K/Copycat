#pragma once
#include <cstddef>
#include <utility>
#include <string>
#include <vector>
#include <optional>
#include <array>
#include <algorithm>
namespace copycat {
constexpr unsigned port = 9159;
constexpr size_t max_text = 1024 * 1024; // new bound, not recovered
struct Peer { std::string ip, host, status = "Ready"; bool checked = false; };
inline bool valid_ip(const std::string& s) {
    unsigned count=0, value=0, digits=0;
    bool leading_zero=false;
    for (char c : s) {
        if (c=='.') { if (!digits || ++count>3) return false; value=digits=0; leading_zero=false; }
        else if (c>='0' && c<='9') { if (!digits) leading_zero=(c=='0'); if (++digits>3 || (digits>1 && leading_zero)) return false; value=value*10+(c-'0'); if (value>255) return false; }
        else return false;
    }
    return count==3 && digits!=0;
}
inline bool known(const std::vector<Peer>& peers, const std::string& ip) {
    return std::any_of(peers.begin(),peers.end(),[&](const Peer& p){return p.ip==ip;});
}
struct ClipboardState {
    std::optional<std::string> previous;
    void seed(const std::string& text) { previous=text; }
    bool changed(const std::string& text) {
        bool result=previous && *previous!=text;
        previous=text; return result;
    }
};
}
