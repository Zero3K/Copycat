#pragma once
#include <cstdint>
#include "form_state_reference.hpp"

namespace recovered::network {
// Semantic translation of the seven native Winsock ActiveX event callbacks.
// Adapter methods correspond to control dispatch IDs, not raw socket APIs.
// This is a reference model; the Win32 application uses bounded async I/O.
using State = recovered::FormState;
// 0040C390; SendData(VT_BSTR), member 0x43.
template<class Socket> void client_connect(State& state,Socket& socket){
    socket.SendData(state.clipboard);
}
// 0040C620; SendComplete calls Close (member 0x46), does not set success.
template<class Socket> void client_send_complete(Socket& socket){socket.Close();}
// 0040C4E0 and 0040DE60: both clear the same word before Close.
template<class Socket> void socket_error(State& state,Socket& socket){
    state.send_ok=false; socket.Close();
}
// 0040C7A1 and 0040C948: pump at least once; abort on shutdown.
template<class Socket> bool wait_for_closed(State& state,Socket& socket){
    do { socket.DoEvents(); if(state.stopping)return false; } while(socket.State()!=0);
    return true;
}
// 0040C700: Server_Close, then Listen (member 0x41).
template<class Socket> void server_close(State& state,Socket& socket){
    socket.Close(); if(wait_for_closed(state,socket))socket.Listen();
}
// 0040C8A0: close the single server control, wait, Accept(requestID).
// 0040C9D1: VT_BYREF|VT_I4 (0x4003), member 0x42, one argument.
template<class Socket> void server_connection_request(State& state,Socket& socket,std::int32_t request_id){
    socket.Close(); if(wait_for_closed(state,socket))socket.Accept(request_id);
}
// 0040CA60: one GetData argument, VT_BYREF|VT_BSTR (0x4008), member 0x44.
// Event's bytesTotal is not passed as a separate GetData argument. The cache
// is replaced before the authorization branch. No accumulation is shown.
// The actual application deliberately does not reproduce this cache ordering.
template<class Socket,class Apply> void server_data_arrival(State& state,Socket& socket,
        std::int32_t /*bytes_total*/,bool authorized,Apply apply){
    socket.GetData(state.clipboard);
    if(authorized)apply(state.clipboard);
}
}
