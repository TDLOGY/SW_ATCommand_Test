#pragma once

#include "atcore/Interfaces.hpp"

#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace testfakes {

class RecordingLogSink : public atcore::ILogSink {
public:
    void log(atcore::LogLevel level, std::string_view message) override {
        entries.emplace_back(level, std::string(message));
    }

    bool contains(std::string_view needle) const {
        for (const auto& [lvl, msg] : entries) {
            if (msg.find(needle) != std::string::npos) return true;
        }
        return false;
    }

    bool contains_level(atcore::LogLevel target, std::string_view needle) const {
        for (const auto& [lvl, msg] : entries) {
            if (lvl == target && msg.find(needle) != std::string::npos) return true;
        }
        return false;
    }

    void clear() { entries.clear(); }

    std::vector<std::pair<atcore::LogLevel, std::string>> entries;
};

}  // namespace testfakes
