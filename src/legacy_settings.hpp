#pragma once
#include "core.hpp"
#include <istream>
#include <ostream>
#include <cctype>
#include <sstream>
namespace copycat {
// Recovered order from 0040A9C4..0040ADC1 and 0040B686..0040BA34.
// VB Print # formatting inferred from descriptors, not a real settings.dat sample.
struct LegacySettings {
    bool visible = true, auth = true, auto_host = false;
    std::vector<Peer> peers;
};
inline std::string trim_setting(std::string s) {
    auto space=[](unsigned char c){return c==' '||c=='\t'||c=='\r';};
    while(!s.empty()&&space(s.back()))s.pop_back();
    size_t n=0;while(n<s.size()&&space(s[n]))++n;
    return s.substr(n);
}
inline bool legacy_bool(std::string s, bool& result) {
    s=trim_setting(s);
    for(char& c:s)c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if(s=="true"||s=="#true#"||s=="-1"||s=="1"){result=true;return true;}
    if(s=="false"||s=="#false#"||s=="0"){result=false;return true;}
    return false;
}
inline bool safe_setting_line(const std::string& s) {
    return s.size()<=1024 && s.find('\0')==std::string::npos && s.find_first_of("\r\n")==std::string::npos;
}
inline bool read_setting_line(std::istream& in,std::string& s) {
    s.clear();
    // Bound allocations while reading, not after getline. Accept CRLF, CR,
    // LF and a final unterminated line; original runtime details untested.
    for(;;){
        const auto c=in.get();
        if(c==std::char_traits<char>::eof())return in.eof()&&!in.bad()&&!s.empty();
        if(c=='\n')return true;
        if(c=='\r'){if(in.peek()=='\n')in.get();return !in.bad();}
        if(c==0||s.size()>=1024)return false;
        s.push_back(static_cast<char>(c));
    }
}
inline bool read_legacy_settings(std::istream& in,LegacySettings& out) {
    LegacySettings tmp;std::string a,b,c;
    if(!read_setting_line(in,a)||!legacy_bool(a,tmp.visible)||
       !read_setting_line(in,b)||!legacy_bool(b,tmp.auth)||
       !read_setting_line(in,c)||!legacy_bool(c,tmp.auto_host))return false;
    while(in.peek()!=std::char_traits<char>::eof()) {
        if(tmp.peers.size()>=1024||!read_setting_line(in,a)||!read_setting_line(in,b)||!read_setting_line(in,c))return false;
        bool checked=false;
        if(!valid_ip(a)||a=="255.255.255.255"||known(tmp.peers,a)||!legacy_bool(c,checked))return false;
        tmp.peers.push_back(Peer{a,b=="(unknown)"?"":b,"Ready",checked});
    }
    if(in.bad()||(!in.eof()&&in.fail()))return false;
    out=std::move(tmp);return true;
}
// Previous reconstruction format (not the original VB6 format). Accept
// only complete, bounded records and commit the entire configuration at once.
inline bool read_native_v1_settings(std::istream& in,LegacySettings& out) {
    std::string line;
    if(!read_setting_line(in,line)||line!="Copycat reconstruction settings 1")return false;
    LegacySettings tmp;
    if(!read_setting_line(in,line))return false;
    std::istringstream options(line);std::string a,h,extra;
    if(!(options>>a>>h)||(options>>extra)||!legacy_bool(a,tmp.auth)||!legacy_bool(h,tmp.auto_host))return false;
    while(in.peek()!=std::char_traits<char>::eof()){
        if(tmp.peers.size()>=1024||!read_setting_line(in,line))return false;
        std::istringstream row(line);std::string flag,ip;bool checked=false;
        if(!(row>>flag>>ip)||(row>>extra)||!legacy_bool(flag,checked)||!valid_ip(ip)||ip=="255.255.255.255"||known(tmp.peers,ip))return false;
        tmp.peers.push_back(Peer{ip,"","Ready",checked});
    }
    if(in.bad()||(!in.eof()&&in.fail()))return false;
    out=std::move(tmp);return true;
}
// Seekable settings stream: only fall back when the first format fails.
inline bool read_native_or_legacy_settings(std::istream& in,LegacySettings& out) {
    const auto pos=in.tellg();
    if(read_legacy_settings(in,out))return true;
    if(pos==std::istream::pos_type(-1)||in.bad())return false;
    in.clear();in.seekg(pos);
    return in&&read_native_v1_settings(in,out);
}
inline bool write_legacy_settings(std::ostream& out,const LegacySettings& s) {
    if(s.peers.size()>1024)return false;
    std::vector<Peer> seen;
    for(const auto& p:s.peers){if(!valid_ip(p.ip)||p.ip=="255.255.255.255"||known(seen,p.ip)||!safe_setting_line(p.host))return false;seen.push_back(p);}
    auto vb=[](bool b){return b?"True":"False";};
    // Inferred Print # formatting: numeric padding and textual Booleans.
    out<<vb(s.visible)<<"\r\n "<<int(s.auth)<<" \r\n "<<int(s.auto_host)<<" \r\n";
    for(const auto& p:s.peers)out<<p.ip<<"\r\n"<<(p.host.empty()?"(unknown)":p.host)<<"\r\n"<<vb(p.checked)<<"\r\n";
    return bool(out);
}
// Production compares incoming IPv4 addresses only, irrespective of send
// checkboxes. The original also compared RemoteHost; see offline reference.
// An unknown allowed peer must never be auto-enabled.
inline bool record_received_peer(std::vector<Peer>& peers,const std::string& ip,bool auth) {
    if(!valid_ip(ip))return false;
    for(auto& p:peers)if(p.ip==ip){p.status="Received Clipboard";return true;}
    if(auth||peers.size()>=1024)return false;
    peers.push_back(Peer{ip,"","Received Clipboard",false});return true;
}
}
