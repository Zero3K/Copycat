#pragma once
namespace copycat {
class SettingsSession {
    bool may_save_=true;
public:
    void startup_result(bool loaded_or_missing) noexcept {may_save_=loaded_or_missing;}
    void confirmed_import() noexcept {may_save_=true;}
    bool may_save() const noexcept {return may_save_;}
};
}
