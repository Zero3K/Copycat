#pragma once
#include "core.hpp"
#include <string_view>
namespace copycat {
// Deliberate reconstruction policy: one nonempty text payload per orderly
// TCP EOF. No application framing is proven in the original binary.
// A reset, empty connection, overflow or embedded NUL cannot replace clipboard.
class ReceiveBuffer {
    std::string data_;
    bool failed_=false, finished_=false;
public:
    bool append(std::string_view bytes){
        if(failed_||finished_)return false;
        if(bytes.size()>max_text-data_.size() || bytes.find('\0')!=std::string_view::npos){
            fail(); return false;
        }
        data_.append(bytes.data(),bytes.size()); return true;
    }
    void fail(){failed_=true;data_.clear();}
    std::optional<std::string> finish(bool orderly_eof){
        if(failed_||finished_||!orderly_eof)return std::nullopt;
        finished_=true;
        if(data_.empty())return std::nullopt;
        return std::move(data_);
    }
};
}
