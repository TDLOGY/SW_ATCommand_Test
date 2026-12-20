#pragma once

#include "atcore/Interfaces.hpp"

#include <array>
#include <string>

namespace atcore {

constexpr size_t kMaxUserCommands = 14;

struct AppConfig {
    std::string port = "COM1";
    int baudrate = 115200;
    std::array<std::string, kMaxUserCommands> user_commands{};
};

AppConfig load_xml_config(IFileSystem& fs, const std::string& path);
bool save_xml_config(IFileSystem& fs, const std::string& path, const AppConfig& cfg);

}  // namespace atcore
