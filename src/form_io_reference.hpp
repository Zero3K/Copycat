#pragma once
#include "form_state_reference.hpp"
#include "receive_decision_reference.hpp"
namespace recovered {
// ServerDataArrival's original branch and comparison are now modeled in
// receive_decision_reference.hpp. The production receiver retains its own
// buffered and strictly IP-based authorization policy.
// 0040B580 settings writer: original form Visible, chkAuth, chkGetHost,
// then each list item's +4c, +24, +a0 getters; VB Print # descriptors.
// Readback at 0040A9C4..0040AF24 uses Input # and Line Input #.
template<class File,class Form>
void save_settings(File& file,Form& form){
    file.PrintBoolean(form.Visible());
    file.PrintInteger(form.AuthValue());
    file.PrintInteger(form.AutoHostValue());
    for(auto& item:form.Items()){
        file.PrintString(item.Key());
        file.PrintString(item.Text());
        file.PrintBoolean(item.Checked());
    }
}
}
