#pragma once
#include "core.hpp"
#include "socket_platform.hpp"
#include <string_view>
namespace copycat::machine {
// 004071C9..004072A0: empty InputBox result exits; nonempty text
// is tested for the presence of a dot before the duplicate-list loop.
// This is a recovered preliminary check, NOT an IPv4 validator.
enum class InputGate { cancelled, retry, inspect_list };
inline InputGate original_input_gate(std::string_view input) {
    if(input.empty()) return InputGate::cancelled;
    return input.find('.')==std::string_view::npos ? InputGate::retry : InputGate::inspect_list;
}
// Deliberately stricter native reconstruction (never send to broadcast).
inline bool usable_address(const std::string& ip) {
    const auto resolved=socket_platform::resolve_ipv4(ip);
    return resolved && *resolved!="255.255.255.255";
}
enum class AddResult { added, invalid, duplicate, full };
inline AddResult add_result(const std::vector<Peer>& peers,const std::string& ip) {
    if(!usable_address(ip)) return AddResult::invalid;
    if(known(peers,ip)) return AddResult::duplicate;
    if(peers.size()>=1024) return AddResult::full;
    return AddResult::added;
}
// 00407ACD: ListItems.Add receives the input as Key and Text.
// 004083CE..004083E6: lookup uses Key and replaces Text with host result.
// The native UI keeps the IP visible even when a hostname is available.
inline std::string original_display(const Peer& p) {return p.host.empty()?p.ip:p.host;}
// 4073EF: first exact key match; 4075A7 compares Text with Key.
// Both warning branches return to InputBox (40788B / 407A00).
inline std::string duplicate_warning(std::string_view key,std::string_view display) {
    std::string message="The IP Address that you have entered already exists in the list!\r\nIP:";
    message+=key;
    if(display!=key) {message+="\r\nHostName:";message+=display;}
    return message;
}
inline std::optional<std::string> original_duplicate_warning(const std::vector<Peer>& peers,
    std::string_view input) {
    for(const auto& p:peers)if(p.ip==input)return duplicate_warning(p.ip,original_display(p));
    return {};
}
inline std::string visible_label(const Peer& p) {return p.host.empty()?p.ip:p.host+" ("+p.ip+")";}
inline std::optional<size_t> selected_index(const std::vector<Peer>& peers,int index) {
    if(index<0 || static_cast<size_t>(index)>=peers.size())return {};
    return static_cast<size_t>(index);
}
inline bool remove_selected(std::vector<Peer>& peers,int index) {
    auto i=selected_index(peers,index);if(!i)return false;
    peers.erase(peers.begin()+*i);return true;
}
// 0040BF9B and 0040C28B: original VB event values.
constexpr bool delete_key(unsigned key) {return key==0x2e;}
constexpr bool popup_button(unsigned button) {return button==2;}
inline constexpr char query_status[]="Querying IP...";
inline constexpr char ready_status[]="Ready";
inline constexpr char added_status[]="Added";
inline std::string original_status(std::string_view clock,std::string_view action) {
    return "("+std::string(clock)+") "+std::string(action);
}
// 00406D52..00406EAE: version construction and original About message.
inline std::string about_text() {
    return "Copycat (version 1.0.17)\r\n"
           "Created by Cliff Cawley\r\n"
           "http://www.r2.com.au\r\n\r\n"
           "Add Machines that you want to send your clipboard to (Only text will be sent).  \r\n"
           "You will have to also have installed on the other machine for the copy to work.\r\n"
           "The clipboard will only get copied to another machine if it has a check next to that machine's name or IP address.";
}
}
