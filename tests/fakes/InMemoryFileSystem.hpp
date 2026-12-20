#pragma once

#include "atcore/Interfaces.hpp"

#include <map>
#include <optional>
#include <string>

namespace testfakes {

class InMemoryFileSystem : public atcore::IFileSystem {
public:
    bool exists(const std::string& path) const override {
        return files.find(path) != files.end();
    }

    std::optional<std::string> read_text(const std::string& path) const override {
        auto it = files.find(path);
        if (it == files.end()) return std::nullopt;
        return it->second;
    }

    bool write_text(const std::string& path, const std::string& content) override {
        if (fail_writes) return false;
        files[path] = content;
        return true;
    }

    bool append_text(const std::string& path, const std::string& content) override {
        if (fail_writes) return false;
        files[path] += content;
        return true;
    }

    bool fail_writes = false;
    std::map<std::string, std::string> files;
};

}  // namespace testfakes
