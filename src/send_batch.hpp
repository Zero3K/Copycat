#pragma once
#include "core.hpp"
#include <utility>
namespace copycat {
// The original timer uses one client and visits the checked rows in list order.
// Snapshot text and selected addresses; recheck selection before dispatch so a
// user can revoke a pending destination. The GUI owns the single in-flight socket.
class SendBatch {
    std::vector<std::string> pending_;
    size_t next_ = 0;
    std::string text_;
public:
    bool pending() const { return next_ < pending_.size(); }
    const std::string& text() const { return text_; }
    void clear() { pending_.clear(); next_=0; text_.clear(); }
    void begin(const std::vector<Peer>& peers, std::string text) {
        clear(); text_=std::move(text);
        for(const auto& p:peers) if(p.checked) pending_.push_back(p.ip);
    }
    std::optional<Peer> next(const std::vector<Peer>& current) {
        while(pending()) {
            const auto& ip=pending_[next_++];
            auto p=std::find_if(current.begin(),current.end(),[&](const Peer& p){return p.checked && p.ip==ip;});
            if(p!=current.end()) return *p;
        }
        return {};
    }
};
}
