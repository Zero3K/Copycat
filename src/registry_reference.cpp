// Win32 semantic equivalents of the original VB6 registry helpers.
// Not called by the reconstruction; no automatic registry writes or startup.
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>
#include <optional>
#include <vector>
#include <cstdint>
#include "registry_decode.hpp"
namespace recovered {
namespace {
struct Key { HKEY h=nullptr; ~Key(){if(h)RegCloseKey(h);} Key()=default; Key(const Key&)=delete; Key& operator=(const Key&)=delete; };
}
// 00410680 -> 004103B0. The original handles REG_SZ and REG_BINARY,
// converting a two-byte binary integer to text. Modern defensive limits and
// error propagation are deliberate, not claims about the original behavior.
std::optional<std::string> read_registry(HKEY root,const char* subkey,const char* name){
    Key key;
    if(RegOpenKeyExA(root,subkey,0,KEY_QUERY_VALUE,&key.h)!=ERROR_SUCCESS)return {};
    DWORD type=0,n=0;
    if(RegQueryValueExA(key.h,name,nullptr,&type,nullptr,&n)!=ERROR_SUCCESS || n>1024*1024)return {};
    if(type!=REG_SZ && type!=REG_BINARY)return {};
    const DWORD expected_type=type;
    std::vector<BYTE> data(n+1,0);
    if(RegQueryValueExA(key.h,name,nullptr,&type,data.data(),&n)!=ERROR_SUCCESS)return {};
    if(n>data.size()-1 || type!=expected_type)return {};
    return decode_registry_value(type,data.data(),n);
}
// 004107C0: RegCreateKeyA -> RegSetValueExA(REG_SZ) -> RegCloseKey.
// Original passes Len(BSTR) without the terminator; use ANSI byte count + 1
// instead for well-formed registry strings. This helper is not wired to UI.
LONG write_registry_string(HKEY root,const char* subkey,const char* name,const std::string& text){
    const auto count=native_registry_write_count(text);
    if(!count)return ERROR_INVALID_PARAMETER;
    Key key;
    LONG rc=RegCreateKeyExA(root,subkey,0,nullptr,0,KEY_SET_VALUE,nullptr,&key.h,nullptr);
    if(rc!=ERROR_SUCCESS)return rc;
    return RegSetValueExA(key.h,name,0,REG_SZ,reinterpret_cast<const BYTE*>(text.c_str()),static_cast<DWORD>(*count));
}
// 00410910: original creates/opens the key and deletes the named value.
// Avoid creating a key just to delete a value in this reference equivalent.
LONG delete_registry_value(HKEY root,const char* subkey,const char* name){
    Key key;
    LONG rc=RegOpenKeyExA(root,subkey,0,KEY_SET_VALUE,&key.h);
    if(rc!=ERROR_SUCCESS)return rc;
    return RegDeleteValueA(key.h,name);
}
// 00410A20: ANSI conversion then RegDeleteKeyA. Nonrecursive.
LONG delete_registry_key(HKEY root,const char* subkey){
    return RegDeleteKeyA(root,subkey);
}
}
#endif
