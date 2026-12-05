#pragma once
#include <string>
#include <utility>
#include "startup_reference.hpp"
namespace recovered {
// Semantic state only: not a C++ overlay of the x86 VB6 object.
// BSTR is UTF-16 in memory; no claim about TCP encoding.
struct FormState {
    bool debug=false;                 // word +34h, initialized at 4087D5
    std::u16string clipboard;         // BSTR +38h
    bool suppress_unload_save=false;  // word +3Ch
    bool stopping=false;              // word +3Eh
    std::u16string application_directory; // BSTR +40h, trailing backslash
    bool send_ok=false;               // word +44h
};
// Successful normal flow only; no registry/file changes here.
inline void begin_startup_route(FormState& f,copycat::startup::Route route) {
    f.debug=false;
    if(route==copycat::startup::Route::duplicate) {
        f.suppress_unload_save=true; // 408A2E
        f.stopping=true;             // 408A3E
    }
}
inline void finish_uninstall_cleanup(FormState& f) noexcept {
    f.suppress_unload_save=true; // 409E8C, after settings deletion attempt
}
inline void request_explicit_exit(FormState& f) noexcept {f.stopping=true;} // 408000
inline bool original_unload_persists(const FormState& f) noexcept {return !f.suppress_unload_save;}
inline void assign_application_directory(FormState& f,std::u16string path) {
    if(path.empty() || path.back()!=u'\\')path+=u'\\';
    f.application_directory=std::move(path);
}
// 40B5C5 / 40B61A bypass both settings and autostart work when nonzero.
template<class SaveSettings,class SaveStartup>
void original_form_unload(const FormState& f,SaveSettings settings,SaveStartup startup) {
    if(!original_unload_persists(f))return;
    settings();startup();
}
}
