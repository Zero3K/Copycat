#include "form_layout.hpp"
#include <cassert>
#include <string_view>
using namespace copycat::layout;
int main(){
    static_assert(native_client_width==409 && native_client_height==380);
    static_assert(list_pixels.x==24 && list_pixels.y==112);
    static_assert(list_pixels.w==361 && list_pixels.h==177);
    static_assert(add_pixels.x==288 && add_pixels.y==296);
    static_assert(add_pixels.w==97 && add_pixels.h==25);
    static_assert(list_pixels.y+list_pixels.h < add_pixels.y);
    static_assert(std::string_view(machine_column)=="Machine");
    static_assert(std::string_view(status_column)=="Status");
    static_assert(options_frame_pixels.x==8 && options_frame_pixels.y==8);
    static_assert(options_frame_pixels.w==393 && options_frame_pixels.h==73);
    static_assert(mirror_frame_pixels.x==8 && mirror_frame_pixels.y==88);
    static_assert(mirror_frame_pixels.w==393 && mirror_frame_pixels.h==241);
    static_assert(auth_pixels.x==18 && auth_pixels.y==27 && auth_pixels.w==233 && auth_pixels.h==13);
    static_assert(host_pixels.x==18 && host_pixels.y==43 && host_pixels.w==121 && host_pixels.h==13);
    static_assert(autostart_pixels.x==18 && autostart_pixels.y==59 && autostart_pixels.w==137 && autostart_pixels.h==13);
    static_assert(std::string_view(options_font_face)=="MS Sans Serif");
    static_assert(options_font_size_10000==82500 && options_font_weight==700);
    assert(px96(1440)==96);
}
