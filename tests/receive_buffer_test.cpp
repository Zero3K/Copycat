#include "receive_buffer.hpp"
#include <cassert>
using namespace copycat;
int main(){
    ReceiveBuffer b;
    assert(b.append("abc"));assert(!b.finish(false));assert(b.append("def"));
    auto result=b.finish(true);assert(result && *result=="abcdef");
    assert(!b.finish(true));assert(!b.append("more"));
    ReceiveBuffer empty;assert(!empty.finish(true));
    ReceiveBuffer nul;assert(!nul.append(std::string_view("a\0b",3)));assert(!nul.finish(true));
    ReceiveBuffer reset;assert(reset.append("partial"));reset.fail();assert(!reset.finish(true));
    ReceiveBuffer bound;assert(bound.append(std::string(max_text,'x')));assert(!bound.append("x"));assert(!bound.finish(true));
    ReceiveBuffer exact;assert(exact.append(std::string(max_text,'x')));assert(exact.finish(true)->size()==max_text);
    ReceiveBuffer high;assert(high.append("\xe9\x80"));assert(high.finish(true)==std::string("\xe9\x80"));
}
