#pragma once
#include <winsock2.h>
#include <optional>
#include <string>
namespace copycat {
// 00410070, 004100B0: paired WSAStartup(1.1) and WSACleanup.
// Scope balances successful startup even on invalid input / lookup failure.
class LegacyWinsockSession {
    bool started_=false;
public:
    LegacyWinsockSession(){WSADATA data{};started_=WSAStartup(MAKEWORD(1,1),&data)==0;}
    ~LegacyWinsockSession(){if(started_)WSACleanup();}
    LegacyWinsockSession(const LegacyWinsockSession&)=delete;
    LegacyWinsockSession& operator=(const LegacyWinsockSession&)=delete;
    explicit operator bool() const noexcept{return started_;}
};
// 004101A0: inet_addr, gethostbyaddr(AF_INET,4), copy h_name.
inline std::optional<std::string> legacy_reverse_lookup(const std::string& ip){
    LegacyWinsockSession session;
    if(!session)return std::nullopt;
    unsigned long address=inet_addr(ip.c_str());
    if(address==INADDR_NONE)return std::nullopt;
    const hostent* host=gethostbyaddr(reinterpret_cast<const char*>(&address),4,AF_INET);
    if(!host||!host->h_name||!*host->h_name)return std::nullopt;
    return std::string(host->h_name);
}
}
