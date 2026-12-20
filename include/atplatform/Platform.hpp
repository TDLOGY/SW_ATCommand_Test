#pragma once

#include "atcore/Interfaces.hpp"

#include <memory>
#include <string>
#include <vector>

namespace atplatform {

struct SerialPortInfo {
    std::string name;
    std::string description;
};

std::vector<SerialPortInfo> enumerate_serial_ports();
std::unique_ptr<atcore::ISerialTransport> create_serial_transport();

class SteadyClock : public atcore::IClock {
public:
    int64_t now_ms() const override;
    std::string format_csv_timestamp() const override;
};

class StdFileSystem : public atcore::IFileSystem {
public:
    bool exists(const std::string& path) const override;
    std::optional<std::string> read_text(const std::string& path) const override;
    bool write_text(const std::string& path, const std::string& content) override;
    bool append_text(const std::string& path, const std::string& content) override;
};

}  // namespace atplatform
