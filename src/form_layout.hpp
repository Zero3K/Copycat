#pragma once
namespace copycat::layout {
// Candidate twip coordinates from packed form records. The ListView dimensions
// independently match its serialized ActiveX HIMETRIC extent (9551 x 4683).
struct Point {int x,y;};
struct Rect {int x,y,w,h;};
// Form1 tag 0x35 at 0x2537, followed by four DWORDs. Client semantics
// inferred from matching margins; not captured from a running form.
inline constexpr Rect form_client_candidate{45,330,6135,5055};
inline constexpr Rect options_frame_bounds{120,120,5895,1095};
inline constexpr Rect mirror_frame_bounds{120,1320,5895,3615};
inline constexpr Point options_frame{120,120};
inline constexpr Point mirror_frame{120,1320};
inline constexpr Rect authorization{150,285,3495,195};
inline constexpr Rect auto_hostname{150,525,1815,195};
// Recovered geometry only; the original AutoStart option remains disabled.
inline constexpr Rect auto_start{150,765,2055,195};
inline constexpr char options_font_face[]="MS Sans Serif";
inline constexpr int options_font_size_10000=82500;
inline constexpr int options_font_weight=700;
inline constexpr Rect mirror_list{240,360,5415,2655};
inline constexpr Rect add_machine{4200,3120,1455,375};
inline constexpr char machine_column[]="Machine";
inline constexpr char status_column[]="Status";
constexpr int px96(int twips) {return (twips+7)/15;}
constexpr Rect absolute_pixels(Point parent,Rect child) {
    return {px96(parent.x+child.x),px96(parent.y+child.y),px96(child.w),px96(child.h)};
}
inline constexpr int native_client_width=px96(form_client_candidate.w);
// 43 extra pixels for the reconstruction-only sharing/import/export controls.
inline constexpr int native_client_height=px96(form_client_candidate.h)+43;
inline constexpr auto options_frame_pixels=absolute_pixels({0,0},options_frame_bounds);
inline constexpr auto mirror_frame_pixels=absolute_pixels({0,0},mirror_frame_bounds);
inline constexpr auto auth_pixels=absolute_pixels(options_frame,authorization);
inline constexpr auto host_pixels=absolute_pixels(options_frame,auto_hostname);
inline constexpr auto autostart_pixels=absolute_pixels(options_frame,auto_start);
inline constexpr auto list_pixels=absolute_pixels(mirror_frame,mirror_list);
inline constexpr auto add_pixels=absolute_pixels(mirror_frame,add_machine);
}
