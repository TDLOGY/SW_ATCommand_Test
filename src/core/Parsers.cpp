#include "atcore/Parsers.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>

namespace atcore {

namespace {

std::string trim(std::string_view sv) {
    size_t start = 0;
    while (start < sv.size() && std::isspace(static_cast<unsigned char>(sv[start]))) {
        ++start;
    }
    size_t end = sv.size();
    while (end > start && std::isspace(static_cast<unsigned char>(sv[end - 1]))) {
        --end;
    }
    return std::string(sv.substr(start, end - start));
}

void remove_all(std::string& s, std::string_view token) {
    if (token.empty()) return;
    size_t pos = 0;
    while ((pos = s.find(token, pos)) != std::string::npos) {
        s.erase(pos, token.size());
    }
}

std::string clean_value_after_prefix(std::string_view line, std::string_view prefix) {
    auto pos = line.find(prefix);
    if (pos == std::string_view::npos) return {};
    std::string val(line.substr(pos + prefix.size()));
    remove_all(val, "\r");
    remove_all(val, "\n");
    val = trim(val);
    if (val.size() >= 2 && val.compare(val.size() - 2, 2, "OK") == 0) {
        if (val.size() == 2 || std::isspace(static_cast<unsigned char>(val[val.size() - 3]))) {
            val.erase(val.size() - 2);
        }
    }
    if (!val.empty() && val.front() == ':') {
        val.erase(0, 1);
    }
    return trim(val);
}

bool is_all_hex(std::string_view sv) {
    if (sv.empty()) return false;
    return std::all_of(sv.begin(), sv.end(), [](unsigned char c) {
        return std::isxdigit(c) != 0;
    });
}

bool is_all_digits(std::string_view sv) {
    if (sv.empty()) return false;
    return std::all_of(sv.begin(), sv.end(), [](unsigned char c) {
        return std::isdigit(c) != 0;
    });
}

}  // namespace

std::optional<std::string> parse_cgmi(std::string_view line) {
    if (line.find("+CGMI") == std::string_view::npos) return std::nullopt;
    std::string val = clean_value_after_prefix(line, "+CGMI");
    if (val.empty()) return std::nullopt;
    return val;
}

std::optional<std::string> parse_cgmm(std::string_view line) {
    if (line.find("+CGMM") == std::string_view::npos) return std::nullopt;
    std::string val = clean_value_after_prefix(line, "+CGMM");
    if (val.empty()) return std::nullopt;
    return val;
}

void parse_ati_line(std::string_view line, DeviceInfo& info) {
    if (line.find("LYNQ") != std::string_view::npos) {
        info.manufacturer = Manufacturer::Lynq;
    }
    if (line.find("Quectel") != std::string_view::npos) {
        info.manufacturer = Manufacturer::Quectel;
    }
    if (line.find("Model") != std::string_view::npos) {
        std::string val = clean_value_after_prefix(line, "Model");
        if (!val.empty()) {
            info.model = std::move(val);
        }
    }
    if (line.find("Manufacturer") != std::string_view::npos) {
        std::string val = clean_value_after_prefix(line, "Manufacturer");
        if (!val.empty()) {
            info.manufacturer_name = std::move(val);
        }
    }
    if (line.find("IMEI") != std::string_view::npos) {
        std::string val(line);
        remove_all(val, "IMEI");
        remove_all(val, "\r");
        remove_all(val, "\n");
        remove_all(val, "OK");
        remove_all(val, ":");
        remove_all(val, " ");
        if (!val.empty()) {
            info.module_imei = std::move(val);
        }
    }
}

std::optional<BandSupport> parse_cnbp_bands(std::string_view line) {
    constexpr std::string_view kPrefix = "+CNBP: ";
    auto pos = line.find(kPrefix);
    if (pos == std::string_view::npos) return std::nullopt;

    std::string_view rest = line.substr(pos + kPrefix.size());
    auto first_comma = rest.find(',');
    if (first_comma == std::string_view::npos) return std::nullopt;

    std::string_view after_first = rest.substr(first_comma + 1);
    auto second_comma = after_first.find(',');
    std::string hex_str = trim(
        second_comma == std::string_view::npos
            ? after_first
            : after_first.substr(0, second_comma));
    if (hex_str.empty()) return std::nullopt;

    char* end_ptr = nullptr;
    unsigned long long mask = std::strtoull(hex_str.c_str(), &end_ptr, 16);
    if (end_ptr == hex_str.c_str() || (end_ptr && *end_ptr != '\0')) {
        return std::nullopt;
    }

    BandSupport result;
    result.fdd = "LTE-FDD: ";
    result.tdd = "LTE-TDD: ";
    for (int i = 0; i < 32; ++i) {
        if (((mask >> i) & 0x1ULL) != 0ULL) {
            result.fdd += "B" + std::to_string(i + 1) + " ";
        }
    }
    for (int i = 32; i < 41; ++i) {
        if (((mask >> i) & 0x1ULL) != 0ULL) {
            result.tdd += "B" + std::to_string(i + 1) + " ";
        }
    }
    return result;
}

std::optional<int> parse_csq(std::string_view line) {
    constexpr std::string_view kPrefix = "+CSQ:";
    auto pos = line.find(kPrefix);
    if (pos == std::string_view::npos) return std::nullopt;

    std::string_view rest = line.substr(pos + kPrefix.size());
    size_t i = 0;
    while (i < rest.size() && !std::isdigit(static_cast<unsigned char>(rest[i]))) {
        ++i;
    }
    if (i >= rest.size()) return std::nullopt;

    size_t start = i;
    while (i < rest.size() && std::isdigit(static_cast<unsigned char>(rest[i]))) {
        ++i;
    }
    int rssi = std::atoi(std::string(rest.substr(start, i - start)).c_str());
    if (rssi == 99) return 0;
    if (rssi < 0 || rssi > 31) return std::nullopt;
    return rssi;
}

std::optional<std::string> parse_imsi(std::string_view line) {
    std::string s(line);
    remove_all(s, "OK");
    remove_all(s, "\r");
    remove_all(s, "\n");
    s = trim(s);
    if (s.size() > 10 && is_all_digits(s)) {
        return s;
    }
    return std::nullopt;
}

std::optional<std::string> parse_iccid(std::string_view line) {
    if (line.find("ERROR") != std::string_view::npos) return std::nullopt;
    std::string s(line);
    remove_all(s, "+CICCID:");
    remove_all(s, "+ICCID:");
    remove_all(s, "+QCCID:");
    remove_all(s, " ");
    remove_all(s, "\r");
    remove_all(s, "\n");
    s = trim(s);
    if (s.size() >= 2 && s.compare(s.size() - 2, 2, "OK") == 0) {
        s.erase(s.size() - 2);
    }
    if (s.size() >= 15 && s.size() <= 22 && is_all_hex(s)) {
        return s;
    }
    return std::nullopt;
}

std::optional<int> parse_ciprxget_avail(std::string_view line) {
    constexpr std::string_view kPrefix = "+CIPRXGET: 4,0,";
    auto pos = line.find(kPrefix);
    if (pos == std::string_view::npos) return std::nullopt;

    std::string_view rest = line.substr(pos + kPrefix.size());
    size_t i = 0;
    while (i < rest.size() && rest[i] == ' ') ++i;
    size_t start = i;
    while (i < rest.size() && std::isdigit(static_cast<unsigned char>(rest[i]))) {
        ++i;
    }
    if (i == start) return std::nullopt;
    return std::atoi(std::string(rest.substr(start, i - start)).c_str());
}

std::string sanitize_phone_number(std::string_view raw) {
    std::string out;
    out.reserve(raw.size());
    for (char c : raw) {
        if (c != ' ' && c != '(' && c != ')') {
            out.push_back(c);
        }
    }
    return out;
}

std::string format_sim_imei_csv_row(std::string_view timestamp, const DeviceInfo& info) {
    std::string row;
    row.reserve(timestamp.size() + info.module_imei.size() + info.sim_imsi.size() + info.sim_iccid.size() + 4);
    row.append(timestamp);
    row.push_back(',');
    row.append(info.module_imei);
    row.push_back(',');
    row.append(info.sim_imsi);
    row.push_back(',');
    row.append(info.sim_iccid);
    row.push_back('\n');
    return row;
}

}  // namespace atcore
