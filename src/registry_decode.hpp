#pragma once
#include <cstdint>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
namespace recovered {
// 410869 calls LenBstr before converting to ANSI at 41087A.
// Original length is UTF-16 code units, not ANSI bytes or a terminating NUL.
constexpr std::size_t original_registry_write_count(std::u16string_view value) noexcept {
    return value.size();
}
// Native write length includes the NUL; reject strings that would be truncated
// at an embedded NUL or exceed the existing native 1 MiB limit.
inline std::optional<std::size_t> native_registry_write_count(std::string_view value) noexcept {
    if(value.size()>=1024*1024 || value.find('\0')!=std::string_view::npos)return {};
    return value.size()+1;
}

// 004103B0: type 1 -> NUL-terminated ANSI text; type 3 -> __vbaStrI2.
// Reject malformed data rather than replicate the original fixed-size query.
inline std::optional<std::string> decode_registry_value(std::uint32_t type,
        const unsigned char* data,std::size_t size) {
    if(size>1024*1024 || (!data && size))return {};
    if(type==1){
        std::size_t n=0;while(n<size && data[n])++n;
        if(!n)return std::string{};
        return std::string(reinterpret_cast<const char*>(data),n);
    }
    if(type==3 && size==2){
        int v=int(data[0])|(int(data[1])<<8);
        if(v>=32768)v-=65536;
        return std::to_string(v);
    }
    return {};
}
}
