#include "atcore/XmlConfig.hpp"

#include <cctype>
#include <cstdlib>
#include <sstream>
#include <string_view>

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

std::string xml_escape(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        switch (c) {
            case '&':  out += "&amp;";  break;
            case '<':  out += "&lt;";   break;
            case '>':  out += "&gt;";   break;
            case '"':  out += "&quot;"; break;
            case '\'': out += "&apos;"; break;
            default:   out.push_back(c); break;
        }
    }
    return out;
}

std::string xml_unescape(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '&') {
            auto semi = s.find(';', i + 1);
            if (semi != std::string_view::npos) {
                std::string_view entity = s.substr(i + 1, semi - i - 1);
                if (entity == "amp")       { out.push_back('&');  i = semi; continue; }
                if (entity == "lt")        { out.push_back('<');  i = semi; continue; }
                if (entity == "gt")        { out.push_back('>');  i = semi; continue; }
                if (entity == "quot")      { out.push_back('"');  i = semi; continue; }
                if (entity == "apos")      { out.push_back('\''); i = semi; continue; }
            }
        }
        out.push_back(s[i]);
    }
    return out;
}

std::optional<std::string> extract_tag_value(std::string_view xml, std::string_view tag) {
    std::string open = "<" + std::string(tag) + ">";
    std::string close = "</" + std::string(tag) + ">";
    auto start = xml.find(open);
    if (start == std::string_view::npos) return std::nullopt;
    start += open.size();
    auto end = xml.find(close, start);
    if (end == std::string_view::npos) return std::nullopt;
    return xml_unescape(xml.substr(start, end - start));
}

}  // namespace

AppConfig load_xml_config(IFileSystem& fs, const std::string& path) {
    AppConfig cfg;
    auto content = fs.read_text(path);
    if (!content.has_value() || content->find("<Configuration") == std::string::npos) {
        save_xml_config(fs, path, cfg);
        return cfg;
    }

    if (auto port = extract_tag_value(*content, "Port"); port.has_value()) {
        std::string trimmed = trim(*port);
        if (!trimmed.empty()) {
            cfg.port = std::move(trimmed);
        }
    }

    if (auto baud = extract_tag_value(*content, "Baudrate"); baud.has_value()) {
        int val = std::atoi(trim(*baud).c_str());
        if (val > 0) {
            cfg.baudrate = val;
        }
    }

    if (auto cmd_list = extract_tag_value(*content, "Command"); cmd_list.has_value()) {
        size_t slot = 0;
        size_t pos = 0;
        while (slot < kMaxUserCommands) {
            auto bar = cmd_list->find('|', pos);
            if (bar == std::string::npos) {
                cfg.user_commands[slot] = cmd_list->substr(pos);
                break;
            }
            cfg.user_commands[slot] = cmd_list->substr(pos, bar - pos);
            pos = bar + 1;
            ++slot;
        }
    }

    return cfg;
}

bool save_xml_config(IFileSystem& fs, const std::string& path, const AppConfig& cfg) {
    std::string cmds;
    for (size_t i = 0; i < kMaxUserCommands; ++i) {
        cmds += cfg.user_commands[i];
        if (i + 1 < kMaxUserCommands) {
            cmds.push_back('|');
        }
    }

    std::ostringstream oss;
    oss << "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n"
        << "<Configuration>\n"
        << "  <Serial>\n"
        << "    <Port>" << xml_escape(cfg.port) << "</Port>\n"
        << "    <Baudrate>" << cfg.baudrate << "</Baudrate>\n"
        << "  </Serial>\n"
        << "  <Command>" << xml_escape(cmds) << "</Command>\n"
        << "</Configuration>\n";

    return fs.write_text(path, oss.str());
}

}  // namespace atcore
