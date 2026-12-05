#include "form_state_reference.hpp"
#include "form_io_reference.hpp"
#include "network_reference.hpp"
#include "timer_reference.hpp"
#include "form_reference.hpp"
#include <cassert>
#include <type_traits>
using namespace recovered;
struct Socket {
    std::u16string payload, incoming=u"received";
    bool closed=false;
    void SendData(const std::u16string& s){payload=s;}
    void GetData(std::u16string& s){s=incoming;}
    void Close(){closed=true;}
};
int main(){
    static_assert(std::is_same_v<TimerFormState,network::State>);
    using copycat::startup::Route;
    for(auto route:{Route::normal,Route::duplicate,Route::uninstall}){
        FormState f;f.debug=true;begin_startup_route(f,route);assert(!f.debug);
        assert(f.stopping==(route==Route::duplicate));
        assert(f.suppress_unload_save==(route==Route::duplicate));
        if(route==Route::uninstall)finish_uninstall_cleanup(f);
        int settings=0,startup=0;
        original_form_unload(f,[&]{++settings;},[&]{++startup;});
        assert(settings==(route==Route::normal));assert(startup==settings);
        request_explicit_exit(f);assert(f.stopping);
    }
    FormState f;assign_application_directory(f,u"C:\\Copycat");assert(f.application_directory==u"C:\\Copycat\\");
    assign_application_directory(f,u"C:\\");assert(f.application_directory==u"C:\\");
    Socket s;f.clipboard=u"local";f.send_ok=true;
    network::client_connect(f,s);assert(s.payload==u"local");
    network::socket_error(f,s);assert(timer_send_failed(0,f.send_ok)&&s.closed);
    int applied=0;network::server_data_arrival(f,s,8,false,[&](auto const&){++applied;});
    assert(applied==0&&f.clipboard==u"received");
    network::server_data_arrival(f,s,8,true,[&](auto const& t){assert(t==u"received");++applied;});assert(applied==1);
}
