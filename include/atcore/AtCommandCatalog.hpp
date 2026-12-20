#pragma once

#include <string_view>
#include <vector>

namespace atcore {

struct AtCommandEntry {
    std::string_view cmd;
    std::string_view short_desc;
    std::string_view detail_desc;
};

struct QuickCommandButton {
    std::string_view label;
    std::string_view cmd;
};

const std::vector<AtCommandEntry>& builtin_at_commands();
const std::vector<QuickCommandButton>& common_quick_commands();
const std::vector<QuickCommandButton>& simcom_quick_commands();
const std::vector<QuickCommandButton>& quectel_quick_commands();
const std::vector<QuickCommandButton>& lynq_quick_commands();
const std::vector<QuickCommandButton>& gnss_http_fs_quick_commands();

}  // namespace atcore
