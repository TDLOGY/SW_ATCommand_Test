#pragma once

#include "atcore/Types.hpp"

#include <optional>
#include <string>
#include <string_view>

namespace atcore {

struct BandSupport {
    std::string fdd;
    std::string tdd;
};

std::optional<std::string> parse_cgmi(std::string_view line);
std::optional<std::string> parse_cgmm(std::string_view line);
void parse_ati_line(std::string_view line, DeviceInfo& info);
std::optional<BandSupport> parse_cnbp_bands(std::string_view line);
std::optional<int> parse_csq(std::string_view line);
std::optional<std::string> parse_imsi(std::string_view line);
std::optional<std::string> parse_iccid(std::string_view line);
std::optional<int> parse_ciprxget_avail(std::string_view line);
std::string sanitize_phone_number(std::string_view raw);
std::string format_sim_imei_csv_row(std::string_view timestamp, const DeviceInfo& info);

}  // namespace atcore
