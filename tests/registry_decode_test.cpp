#include "registry_decode.hpp"
#include <iostream>
#define CHECK(x) do { if(!(x)){std::cerr<<"Failed: " #x <<" at "<<__LINE__<<'\n';return 1;} }while(0)
int main(){using recovered::decode_registry_value;
    const unsigned char text[]={'a','b',0,'c'};
    CHECK(decode_registry_value(1,text,4)=="ab");
    CHECK(decode_registry_value(1,text,2)=="ab");
    CHECK(decode_registry_value(1,nullptr,0)=="");
    CHECK(!decode_registry_value(1,nullptr,1));
    const unsigned char minus[]={0xff,0xff},low[]={0,0x80},high[]={0xff,0x7f},one[]={1,0};
    CHECK(decode_registry_value(3,minus,2)=="-1");
    CHECK(decode_registry_value(3,low,2)=="-32768");
    CHECK(decode_registry_value(3,high,2)=="32767");
    CHECK(decode_registry_value(3,one,2)=="1");
    CHECK(!decode_registry_value(3,text,4));
    CHECK(!decode_registry_value(3,one,1));
    CHECK(!decode_registry_value(4,text,4));
    CHECK(!decode_registry_value(1,text,1024*1024+1));
}
