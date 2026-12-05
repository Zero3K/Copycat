#include "clipboard_text.hpp"
#include <cassert>
using namespace copycat;
int main(){
    assert(!decode_clipboard_text(nullptr,0));
    assert(!decode_clipboard_text("x",0));
    assert(decode_clipboard_text("",1)==std::string());
    assert(decode_clipboard_text("abc\0padding",12)=="abc");
    assert(!decode_clipboard_text("abc",3));
    std::string limit(max_text,'a');
    assert(decode_clipboard_text(limit.c_str(),limit.size()+1)==limit);
    assert(!decode_clipboard_text(limit.data(),limit.size()));
    limit+='b';
    assert(!decode_clipboard_text(limit.c_str(),limit.size()+1));
    assert(!writable_clipboard_text(limit));
    assert(writable_clipboard_text(""));
    assert(!writable_clipboard_text(std::string_view("a\0b",3)));
    limit.clear();limit.resize(max_text,'a');assert(writable_clipboard_text(limit));
}
