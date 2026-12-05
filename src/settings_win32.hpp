#pragma once
#include "legacy_settings.hpp"
namespace copycat::win32 {
enum class SettingsLoad { loaded, missing, invalid, io_error };
std::string configuration_path();
SettingsLoad load_settings(const std::string& path, LegacySettings& out, bool allow_native_v1);
// Serialize before touching the destination; replace only after a successful write.
bool save_settings(const std::string& path, const LegacySettings& settings);
}
