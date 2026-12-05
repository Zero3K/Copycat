#include "tray_properties_reference.hpp"
#include <cassert>
int main(){
    using namespace copycat;
    TrayPropertiesReference p;
    assert(p.get_icon()==0); p.set_icon(0x12345678);assert(p.get_icon()==0x12345678);
    p.set_tip("Copycat");assert(p.get_tip_fixed()==std::string("Copycat\0",8)+std::string(56,' '));
    p.set_tip("");assert(p.get_tip_fixed()==std::string(1,'\0')+std::string(63,' '));
    p.set_tip(std::string(64,'x'));assert(p.get_tip_fixed()==std::string(64,'x'));
    auto a=native_tray_tip(std::string(100,'x'));
    assert(a[63]=='\0'&&std::string(a.data())==std::string(63,'x'));
    a=native_tray_tip(std::string_view("a\0b",3));assert(a[0]=='a'&&a[1]=='\0'&&a[2]=='\0');
    a=native_tray_tip("");assert(a[0]=='\0');
}
