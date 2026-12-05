#include "win32_ansi.hpp"
#include "settings_win32.hpp"
#include <fstream>
#include <sstream>
namespace copycat::win32 {
std::string configuration_path(){
    char local[MAX_PATH]{};
    DWORD n=GetEnvironmentVariableA("LOCALAPPDATA",local,MAX_PATH);
    return (n&&n<MAX_PATH)?std::string(local)+"\\Copycat-reconstruction.settings":std::string{};
}
SettingsLoad load_settings(const std::string& path, LegacySettings& out, bool allow_native_v1){
    std::ifstream f(path,std::ios::binary);
    if(!f){
        if(GetFileAttributesA(path.c_str())==INVALID_FILE_ATTRIBUTES){
            auto error=GetLastError();
            if(error==ERROR_FILE_NOT_FOUND||error==ERROR_PATH_NOT_FOUND)return SettingsLoad::missing;
        }
        return SettingsLoad::io_error;
    }
    const bool ok=allow_native_v1?read_native_or_legacy_settings(f,out):read_legacy_settings(f,out);
    return ok?SettingsLoad::loaded:(f.bad()?SettingsLoad::io_error:SettingsLoad::invalid);
}
bool save_settings(const std::string& path,const LegacySettings& settings){
    std::ostringstream data;
    if(!write_legacy_settings(data,settings))return false;
    const auto bytes=data.str();
    char full[MAX_PATH]{}, temp[MAX_PATH]{};char* name=nullptr;
    DWORD n=GetFullPathNameA(path.c_str(),MAX_PATH,full,&name);
    if(!n||n>=MAX_PATH||!name||!*name)return false;
    // GetTempFileName requires a directory. Keep the temp file on the same volume.
    std::string directory(full,static_cast<size_t>(name-full));
    if(!GetTempFileNameA(directory.c_str(),"cpy",0,temp))return false;
    bool ok=false;
    {
        std::ofstream f(temp,std::ios::binary|std::ios::trunc);
        f.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));
        f.close();ok=bool(f);
    }
    if(ok&&MoveFileExA(temp,full,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
    DeleteFileA(temp);return false;
}
}
