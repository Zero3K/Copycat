#include "send_batch.hpp"
#include <cassert>
int main(){
    using namespace copycat;
    std::vector<Peer> peers{{"10.0.0.1","","Ready",true},{"10.0.0.2","","Ready",false},{"10.0.0.3","","Ready",true},{"10.0.0.4","","Ready",true}};
    SendBatch batch;
    assert(!batch.pending());
    batch.begin(peers,"test payload");
    assert(batch.pending());
    auto p=batch.next(peers);assert(p && p->ip=="10.0.0.1");
    peers[1].checked=true; // new selection does not join an existing pass
    peers[2].checked=false; // revoke pending destination
    p=batch.next(peers);assert(p && p->ip=="10.0.0.4");
    assert(batch.text()=="test payload");assert(!batch.pending());assert(!batch.next(peers));
    batch.begin(peers,"second");peers.erase(peers.begin());
    p=batch.next(peers);assert(p && p->ip=="10.0.0.2");
    batch.clear();assert(!batch.pending());assert(batch.text().empty());
    batch.begin({},"none");assert(!batch.pending());assert(!batch.next(peers));
}
