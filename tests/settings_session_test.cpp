#include "settings_session.hpp"
#include "legacy_settings.hpp"
#include <cassert>
#include <sstream>
using namespace copycat;
int main(){
    SettingsSession session;assert(session.may_save());
    session.startup_result(false);assert(!session.may_save());
    std::istringstream malformed("True\n1\n0\n192.168.1.3\n");LegacySettings old;
    assert(!read_legacy_settings(malformed,old));assert(!session.may_save());
    std::istringstream valid("True\n1\n0\n192.168.1.3\nHost\nFalse\n");LegacySettings imported;
    assert(read_legacy_settings(valid,imported));assert(!session.may_save());
    session.confirmed_import();assert(session.may_save());
    std::ostringstream serialized;assert(write_legacy_settings(serialized,imported));
    std::istringstream reload(serialized.str());LegacySettings restored;
    assert(read_legacy_settings(reload,restored)&&restored.peers.size()==1&&!restored.peers[0].checked);
    imported.peers[0].host="invalid\nline";std::ostringstream rejected;
    assert(!write_legacy_settings(rejected,imported)&&rejected.str().empty());
    session.startup_result(true);assert(session.may_save());
}
