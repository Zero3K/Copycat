#pragma once
#include <string_view>
#include <vector>
#include <optional>
#include <cstdint>
namespace recovered {
// Offline interpretation of ServerDataArrival's original comparison.
// Do NOT use as a production authorization policy; the native receiver
// continues to use strict IPv4 matching. VB LowerCase locale is not modeled.
inline bool original_ascii_equal_fold(std::u16string_view a,std::u16string_view b) noexcept {
    if(a.size()!=b.size())return false;
    auto lower=[](char16_t c){return c>=u'A'&&c<=u'Z'?static_cast<char16_t>(c+32):c;};
    for(std::size_t i=0;i<a.size();++i)if(lower(a[i])!=lower(b[i]))return false;
    return true;
}
enum class ReceiptKind { existing, reject, new_item };
struct ReceiptDecision {
    ReceiptKind kind;
    std::optional<std::size_t> index;
    std::u16string_view new_key,new_text;
    bool select_new=false,resolve_new=false;
};
inline ReceiptDecision original_receipt_decision(const std::vector<std::u16string_view>& keys,
    std::u16string_view remote_ip,std::u16string_view remote_host,
    std::int16_t auth,std::int16_t auto_host) noexcept {
    // 40CDBF/40CF61 get Key twice; compare against RemoteHostIP (0A)
    // and RemoteHost (04) using rtcLowerCaseVar, VarCmpEq, VarOr.
    for(std::size_t i=0;i<keys.size();++i)
        if(original_ascii_equal_fold(keys[i],remote_ip)||original_ascii_equal_fold(keys[i],remote_host))
            return {ReceiptKind::existing,i,{},{},false,false};
    // 40D5FF: only checkbox value 0 permits insertion.
    if(auth!=0)return {ReceiptKind::reject,std::nullopt,{},{},false,false};
    // 40D634/40D660: RemoteHost twice, Add(Key, Text), no explicit Checked.
    // 40DC28: SelectedItem assignment; 40DCE6: resolve only if == 1.
    return {ReceiptKind::new_item,std::nullopt,remote_host,remote_host,true,auto_host==1};
}
}
