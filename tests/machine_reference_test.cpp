#include "machine_reference.hpp"
#include <cassert>
int main(){
    using namespace copycat;using namespace copycat::machine;
    assert(original_input_gate("")==InputGate::cancelled);
    assert(original_input_gate("localhost")==InputGate::retry);
    assert(original_input_gate(".")==InputGate::inspect_list);
    assert(original_input_gate("999.1.1.1")==InputGate::inspect_list);
    assert(!usable_address("."));assert(!usable_address("999.1.1.1"));
    assert(!usable_address("255.255.255.255"));assert(!usable_address("1.2.3.04"));
    assert(usable_address("192.168.1.2"));
    assert(usable_address("localhost"));
    std::vector<Peer> p{{"192.168.1.2","host","Ready",true},{"192.168.1.3",""}};
    assert(add_result(p,"192.168.1.2")==AddResult::duplicate);
    assert(add_result(p,"192.168.1.4")==AddResult::added);
    assert(add_result(p,"x")==AddResult::invalid);
    assert(original_display(p[0])=="host");assert(visible_label(p[0])=="host (192.168.1.2)");
    assert(visible_label(p[1])=="192.168.1.3");
    assert(!remove_selected(p,-1));assert(!remove_selected(p,2));
    assert(remove_selected(p,0));assert(p.size()==1 && p[0].ip=="192.168.1.3");
    assert(delete_key(46)&&!delete_key(127));assert(popup_button(2)&&!popup_button(1));
    assert(original_status("12:00:00",query_status)=="(12:00:00) Querying IP...");
    assert(about_text().find("Created by Cliff Cawley")!=std::string::npos);
    assert(about_text().find("1.0.17")!=std::string::npos);
}
