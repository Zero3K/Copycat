#include "lifecycle_reference.hpp"
#include "tray_lifecycle_original.hpp"
#include "receive_decision_reference.hpp"
#include <cassert>
using namespace recovered;
int main(){
    using A=StartupAction;
    assert(original_startup_actions(Route::duplicate)==std::vector<A>{A::restore_previous});
    assert((original_startup_actions(Route::uninstall)==std::vector<A>{A::write_metadata,A::uninstall_cleanup}));
    assert((original_startup_actions(Route::normal)==std::vector<A>{A::write_metadata,A::initialize_tray,A::set_server_port,A::set_client_port,A::listen,A::open_settings_append,A::close_settings,A::read_settings,A::read_autostart}));
    assert(original_run_command("C:\\Program Files\\Copycat","Copycat")=="\"C:\\Program Files\\Copycat\\Copycat.exe\"");
    FormState f;
    for(std::int16_t state:{0,1,2,-1}){
        auto p=original_unload_registry_plan(f,"Copycat","Copycat","C:\\Copycat","Copycat",state);
        assert(p.size()==2&&p[0].data==std::to_string(state));
        assert((p[1].operation==copycat::startup::Operation::write_value)==(state==1));
        if(state==1)assert(p[1].data=="\"C:\\Copycat\\Copycat.exe\"");
        else assert(p[1].data.empty());
    }
    f.suppress_unload_save=true;
    assert(original_unload_registry_plan(f,"Copycat","Copycat","C:\\Copycat","Copycat",1).empty());
    auto n=original_tray_record(123);assert(n.size==88&&n.owner==123&&n.id==0&&n.flags==7&&n.callback==0x405&&n.icon==0);
    using T=TrayTeardown;
    for(bool desired:{false,true}){
        std::vector<T> actions; original_tray_teardown(desired,[&](T a){actions.push_back(a);});
        assert(actions.front()==T::close_helper&&actions.back()==T::unregister_class);
        assert(actions.size()==(desired?3:2));if(desired)assert(actions[1]==T::remove_icon);
    }
    std::vector<std::u16string_view> keys{u"192.0.2.1",u"Desk-A"};
    auto a=original_receipt_decision(keys,u"192.0.2.1",u"other",1,0);
    assert(a.kind==ReceiptKind::existing&&a.index==0);
    a=original_receipt_decision(keys,u"192.0.2.2",u"desk-a",1,0);
    assert(a.kind==ReceiptKind::existing&&a.index==1);
    for(int auth:{1,2,-1})assert(original_receipt_decision(keys,u"192.0.2.2",u"new",auth,1).kind==ReceiptKind::reject);
    for(int auto_host:{0,1,2}){
        a=original_receipt_decision(keys,u"192.0.2.2",u"new",0,auto_host);
        assert(a.kind==ReceiptKind::new_item&&a.new_key==u"new"&&a.new_text==u"new"&&a.select_new&&a.resolve_new==(auto_host==1));
    }
}
