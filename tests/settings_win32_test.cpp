#include "win32_ansi.hpp"
#include "settings_win32.hpp"
#include <cassert>
#include <fstream>
#include <iterator>
using namespace copycat;
using namespace copycat::win32;
static std::string contents(const char* path){
    std::ifstream f(path,std::ios::binary);
    return {std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>()};
}
int main(){
    char dir[MAX_PATH]{}, path[MAX_PATH]{};
    const DWORD n=GetTempPathA(MAX_PATH,dir);assert(n&&n<MAX_PATH);
    assert(GetTempFileNameA(dir,"cct",0,path));
    // Only touch the test-owned temporary file, never user configuration.
    {std::ofstream f(path,std::ios::binary);f<<"original malformed settings";assert(f);}
    LegacySettings s;
    assert(load_settings(path,s,true)==SettingsLoad::invalid);
    assert(contents(path)=="original malformed settings");
    s.peers.push_back({"192.0.2.1","bad\nname","Ready",false});
    assert(!save_settings(path,s));assert(contents(path)=="original malformed settings");
    s.peers[0].host="Example";
    assert(save_settings(path,s));LegacySettings loaded;
    assert(load_settings(path,loaded,true)==SettingsLoad::loaded);
    assert(loaded.peers.size()==1&&loaded.peers[0].host=="Example"&&!loaded.peers[0].checked);
    // A handle without FILE_SHARE_DELETE prevents replacement on Windows.
    HANDLE held=CreateFileA(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    assert(held!=INVALID_HANDLE_VALUE);
    const auto previous=contents(path);s.peers[0].host="Changed";
    assert(!save_settings(path,s));assert(contents(path)==previous);CloseHandle(held);
    assert(DeleteFileA(path));assert(load_settings(path,loaded,true)==SettingsLoad::missing);
}
