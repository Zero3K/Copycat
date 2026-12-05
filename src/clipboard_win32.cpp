#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "clipboard_win32.hpp"
#include "clipboard_text.hpp"
namespace copycat::win32 {
namespace {
class ClipboardLock {
    bool open_;
public:
    explicit ClipboardLock(HWND owner):open_(OpenClipboard(owner)!=FALSE){}
    ~ClipboardLock(){if(open_)CloseClipboard();}
    explicit operator bool() const noexcept{return open_;}
    ClipboardLock(const ClipboardLock&)=delete;
    ClipboardLock& operator=(const ClipboardLock&)=delete;
};
class MemoryLock {
    HGLOBAL handle_;
    void* data_;
public:
    explicit MemoryLock(HGLOBAL handle):handle_(handle),data_(GlobalLock(handle)){}
    ~MemoryLock(){if(data_)GlobalUnlock(handle_);}
    void* data() const noexcept{return data_;}
    MemoryLock(const MemoryLock&)=delete;
    MemoryLock& operator=(const MemoryLock&)=delete;
};
}
std::optional<std::string> read_text(HWND owner) {
    ClipboardLock clipboard(owner);
    if(!clipboard)return std::nullopt;
    // A successfully opened clipboard with no text is different from a
    // temporarily locked or malformed clipboard. Cache an empty baseline so
    // a later real text copy can be detected, without sending empty payloads.
    if(!IsClipboardFormatAvailable(CF_TEXT))return std::string{};
    HGLOBAL handle=GetClipboardData(CF_TEXT);
    if(!handle)return std::nullopt;
    MemoryLock memory(handle);
    return decode_clipboard_text(static_cast<const char*>(memory.data()),GlobalSize(handle));
}
bool write_text(HWND owner,const std::string& text) {
    if(!writable_clipboard_text(text))return false;
    HGLOBAL handle=GlobalAlloc(GMEM_MOVEABLE,text.size()+1);
    if(!handle)return false;
    bool copied=false;
    {
        MemoryLock memory(handle);
        if(memory.data()){
            std::memcpy(memory.data(),text.c_str(),text.size()+1);
            copied=true;
        }
    }
    if(!copied){GlobalFree(handle);return false;}
    ClipboardLock clipboard(owner);
    if(!clipboard){GlobalFree(handle);return false;}
    if(!EmptyClipboard() || !SetClipboardData(CF_TEXT,handle)){
        GlobalFree(handle);return false;
    }
    // Ownership has transferred to Windows after successful SetClipboardData.
    return true;
}
}
