#include "ui/MainApp.hpp"

#include "atcore/AtCommandCatalog.hpp"
#include "atcore/Parsers.hpp"

#ifndef SDL_MAIN_HANDLED
#define SDL_MAIN_HANDLED
#endif
#include <SDL.h>
#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <random>
#include <sstream>

namespace atui {

namespace {

constexpr std::array<int, 4> kBaudRates = {9600, 57600, 115200, 921600};
constexpr std::array<const char*, 4> kBaudLabels = {"9600", "57600", "115200", "921600"};
constexpr std::array<const char*, 3> kMqttModes = {"MQTT", "TCP-MQTT", "MQTTS"};
constexpr std::array<const char*, 2> kQosLabels = {"0", "1"};
constexpr std::array<const char*, 4> kLineEndingLabels = {"CRLF", "CR", "LF", "None"};
constexpr std::array<const char*, 4> kLineEndingValues = {"\r\n", "\r", "\n", ""};

// Light Mode semantic colors
constexpr ImVec4 kAccentBlue      = ImVec4(0.145f, 0.388f, 0.922f, 1.0f);  // #2563EB
constexpr ImVec4 kAccentBlueHover = ImVec4(0.114f, 0.306f, 0.847f, 1.0f);  // #1D4ED8
constexpr ImVec4 kAccentBlueAct   = ImVec4(0.118f, 0.251f, 0.686f, 1.0f);  // #1E40AF

constexpr ImVec4 kEmerald         = ImVec4(0.020f, 0.588f, 0.412f, 1.0f);  // #059669
constexpr ImVec4 kEmeraldHover    = ImVec4(0.016f, 0.471f, 0.341f, 1.0f);  // #047857
constexpr ImVec4 kEmeraldAct      = ImVec4(0.024f, 0.373f, 0.275f, 1.0f);  // #065F46

constexpr ImVec4 kDangerRed       = ImVec4(0.863f, 0.149f, 0.149f, 1.0f);  // #DC2626
constexpr ImVec4 kDangerRedHover  = ImVec4(0.725f, 0.110f, 0.110f, 1.0f);  // #B91C1C
constexpr ImVec4 kDangerRedAct    = ImVec4(0.600f, 0.106f, 0.106f, 1.0f);  // #991B1B

constexpr ImVec4 kTextPrimary     = ImVec4(0.067f, 0.094f, 0.153f, 1.0f);  // #111827
constexpr ImVec4 kTextMuted       = ImVec4(0.294f, 0.333f, 0.388f, 1.0f);  // #4B5563
constexpr ImVec4 kConsoleBg       = ImVec4(1.000f, 1.000f, 1.000f, 1.0f);  // #FFFFFF

ImVec4 color_for_level(atcore::LogLevel level) {
    switch (level) {
        case atcore::LogLevel::Tx:        return ImVec4(0.114f, 0.306f, 0.847f, 1.0f);  // #1D4ED8
        case atcore::LogLevel::Rx:        return ImVec4(0.016f, 0.471f, 0.341f, 1.0f);  // #047857
        case atcore::LogLevel::Highlight: return ImVec4(0.706f, 0.325f, 0.035f, 1.0f);  // #B45309
        case atcore::LogLevel::Error:     return ImVec4(0.863f, 0.149f, 0.149f, 1.0f);  // #DC2626
        case atcore::LogLevel::Info:
        case atcore::LogLevel::System:    return ImVec4(0.200f, 0.255f, 0.333f, 1.0f);  // #334155
    }
    return kTextPrimary;
}

ImVec4 color_for_script_status(atcore::StepResultStatus s) {
    switch (s) {
        case atcore::StepResultStatus::Pass:    return kEmerald;
        case atcore::StepResultStatus::Fail:
        case atcore::StepResultStatus::Timeout: return kDangerRed;
        case atcore::StepResultStatus::Running: return kAccentBlue;
        case atcore::StepResultStatus::Skipped: return ImVec4(0.706f, 0.325f, 0.035f, 1.0f);
        case atcore::StepResultStatus::Pending: return kTextMuted;
    }
    return kTextPrimary;
}

bool styled_button(
    const char* label,
    const ImVec4& bg,
    const ImVec4& hover,
    const ImVec4& active,
    const ImVec2& size = ImVec2(0.0f, 0.0f)) {
    ImGui::PushStyleColor(ImGuiCol_Button, bg);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, active);
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    const bool clicked = ImGui::Button(label, size);
    ImGui::PopStyleColor(4);
    return clicked;
}

void section_heading(ImFont* bold_font, const char* title) {
    if (bold_font) ImGui::PushFont(bold_font);
    ImGui::TextColored(kTextPrimary, "%s", title);
    if (bold_font) ImGui::PopFont();
}

std::string find_first_existing_font(std::initializer_list<const char*> candidates) {
    for (const char* path : candidates) {
        std::error_code ec;
        if (std::filesystem::exists(path, ec)) {
            return std::string(path);
        }
    }
    return {};
}

ImFont* load_font_candidate(
    ImGuiIO& io,
    std::initializer_list<const char*> candidates,
    float size_px) {
    const std::string path = find_first_existing_font(candidates);
    if (path.empty()) return nullptr;

    ImFontConfig cfg;
    cfg.OversampleH = 2;
    cfg.OversampleV = 2;
    cfg.PixelSnapH = true;
    return io.Fonts->AddFontFromFileTTF(path.c_str(), size_px, &cfg, io.Fonts->GetGlyphRangesVietnamese());
}

std::string prettify_script_name(const std::filesystem::path& p) {
    std::string stem = p.stem().string();
    std::replace(stem.begin(), stem.end(), '_', ' ');
    std::transform(stem.begin(), stem.end(), stem.begin(), [](unsigned char c) {
        return static_cast<char>(std::toupper(c));
    });
    return stem;
}

std::string trim_crlf(std::string_view sv) {
    while (!sv.empty() && (sv.back() == '\r' || sv.back() == '\n')) {
        sv.remove_suffix(1);
    }
    return std::string(sv);
}

bool contains_icase(std::string_view haystack, std::string_view needle) {
    if (needle.empty()) return true;
    auto it = std::search(
        haystack.begin(), haystack.end(),
        needle.begin(), needle.end(),
        [](char a, char b) {
            return std::tolower(static_cast<unsigned char>(a)) ==
                   std::tolower(static_cast<unsigned char>(b));
        });
    return it != haystack.end();
}

std::string format_console_line_text(const ConsoleLine& line, bool with_timestamps, bool hex_view) {
    std::string body = hex_view ? atcore::format_hex_bytes(line.text) : line.text;
    if (!with_timestamps) return body;
    return "[" + line.timestamp + "] " + body;
}

size_t utf8_next_char(const std::string& s, size_t pos) {
    if (pos >= s.size()) return s.size();
    ++pos;
    while (pos < s.size() && (static_cast<unsigned char>(s[pos]) & 0xC0) == 0x80) {
        ++pos;
    }
    return pos;
}

size_t utf8_char_offset_at_x(const std::string& text, float rel_x) {
    if (rel_x <= 0.0f || text.empty()) return 0;
    size_t prev = 0;
    float prev_x = 0.0f;
    while (prev < text.size()) {
        const size_t next = utf8_next_char(text, prev);
        const float curr_x = ImGui::CalcTextSize(text.c_str(), text.c_str() + next).x;
        if (rel_x < (prev_x + curr_x) * 0.5f) {
            return prev;
        }
        prev = next;
        prev_x = curr_x;
    }
    return text.size();
}

bool is_word_char(unsigned char c) {
    return std::isalnum(c) || c == '_' || c == '-' || c == '+' || c == '.' || c == ':';
}

std::pair<size_t, size_t> word_bounds_at(const std::string& text, size_t col) {
    if (text.empty()) return {0, 0};
    if (col >= text.size()) col = text.size() - 1;
    const bool target_word = is_word_char(static_cast<unsigned char>(text[col]));
    size_t start = col;
    while (start > 0 && is_word_char(static_cast<unsigned char>(text[start - 1])) == target_word) {
        --start;
    }
    size_t end = col + 1;
    while (end < text.size() && is_word_char(static_cast<unsigned char>(text[end])) == target_word) {
        ++end;
    }
    return {start, end};
}

void render_quick_grid(
    const char* table_id,
    const std::vector<atcore::QuickCommandButton>& buttons,
    atcore::AtEngine& engine) {
    if (ImGui::BeginTable(table_id, 2, ImGuiTableFlags_SizingStretchSame)) {
        for (size_t i = 0; i < buttons.size(); ++i) {
            ImGui::TableNextColumn();
            ImGui::PushID(table_id);
            ImGui::PushID(static_cast<int>(i));
            if (ImGui::Button(buttons[i].label.data(), ImVec2(-1.0f, 0.0f))) {
                engine.send_raw(buttons[i].cmd);
            }
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) {
                ImGui::SetTooltip("%s", trim_crlf(buttons[i].cmd).c_str());
            }
            ImGui::PopID();
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
}

}  // namespace

GuiLogSink::GuiLogSink(atcore::IClock& clock) : clock_(clock) {}

void GuiLogSink::log(atcore::LogLevel level, std::string_view message) {
    std::lock_guard<std::mutex> lock(mutex_);
    const std::string ts = clock_.format_csv_timestamp();

    size_t start = 0;
    while (start < message.size()) {
        auto nl = message.find('\n', start);
        if (nl == std::string_view::npos) {
            std::string part(message.substr(start));
            if (!part.empty() && part.back() == '\r') part.pop_back();
            if (!part.empty()) {
                lines_.push_back({level, std::move(part), ts});
            }
            break;
        }
        std::string part(message.substr(start, nl - start));
        if (!part.empty() && part.back() == '\r') part.pop_back();
        if (!part.empty()) {
            lines_.push_back({level, std::move(part), ts});
        }
        start = nl + 1;
    }

    if (lines_.size() > 5000) {
        lines_.erase(lines_.begin(), lines_.begin() + 1000);
        trim_offset_ += 1000;
    }
    ++version_;
}

void GuiLogSink::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    lines_.clear();
    trim_offset_ = 0;
    ++version_;
}

std::string GuiLogSink::copy_all(bool with_timestamps) const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::ostringstream oss;
    for (const auto& line : lines_) {
        if (with_timestamps) {
            oss << "[" << line.timestamp << "] ";
        }
        oss << line.text << '\n';
    }
    return oss.str();
}

uint64_t GuiLogSink::version() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return version_;
}

void GuiLogSink::snapshot_if_changed(
    uint64_t& seen_version,
    uint64_t& seen_trim_offset,
    std::vector<ConsoleLine>& out) const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (seen_version != version_) {
        out = lines_;
        seen_version = version_;
        seen_trim_offset = trim_offset_;
    }
}

MainApp::MainApp()
    : log_sink_(clock_),
      serial_(atplatform::create_serial_transport()),
      engine_(*serial_, clock_, fs_, log_sink_),
      script_report_(std::make_shared<atcore::ScriptReport>()),
      mqtt_handle_(std::make_shared<atcore::MqttSessionHandle>()) {
    serial_->set_rx_callback([this](const uint8_t* data, size_t len) {
        engine_.on_serial_rx(data, len);
    });

    config_ = atcore::load_xml_config(fs_, config_path_);
    for (size_t i = 0; i < kBaudRates.size(); ++i) {
        if (kBaudRates[i] == config_.baudrate) {
            selected_baud_idx_ = static_cast<int>(i);
            break;
        }
    }

    refresh_ports();
    refresh_scripts();
    log_sink_.log(atcore::LogLevel::System, "AT Command Test ready.\n");
}

MainApp::~MainApp() {
    engine_.stop();
    if (serial_) serial_->close();
    engine_.reset(true);
    save_config();
}

void MainApp::set_executable_dir(std::string dir) {
    exe_dir_ = std::move(dir);
    refresh_scripts();
}

float MainApp::s(float px) const {
    return std::round(px * ui_scale_);
}

void MainApp::load_fonts(float ui_scale, float fb_scale) {
    ui_scale_ = (ui_scale > 0.0f) ? ui_scale : 1.0f;
    const float font_scale = ui_scale_ * ((fb_scale > 0.0f) ? fb_scale : 1.0f);
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->Clear();

    const std::initializer_list<const char*> kRegularFonts = {
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "/usr/share/fonts/truetype/inter/Inter-Regular.ttf",
        "/usr/share/fonts/truetype/ubuntu/Ubuntu-R.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/noto/NotoSans-Regular.ttf",
    };

    const std::initializer_list<const char*> kBoldFonts = {
        "C:/Windows/Fonts/segoeuib.ttf",
        "C:/Windows/Fonts/arialbd.ttf",
        "/usr/share/fonts/truetype/inter/Inter-Bold.ttf",
        "/usr/share/fonts/truetype/ubuntu/Ubuntu-B.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
    };

    const std::initializer_list<const char*> kMonoFonts = {
        "C:/Windows/Fonts/consola.ttf",
        "C:/Windows/Fonts/CascadiaMono.ttf",
        "/usr/share/fonts/truetype/jetbrains-mono/JetBrainsMono-Regular.ttf",
        "/usr/share/fonts/truetype/ubuntu/UbuntuMono-R.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf",
    };

    font_ui_ = load_font_candidate(io, kRegularFonts, std::round(15.0f * font_scale));
    if (!font_ui_) {
        font_ui_ = io.Fonts->AddFontDefault();
    }
    io.FontDefault = font_ui_;

    font_tab_bold_ = load_font_candidate(io, kBoldFonts, std::round(15.0f * font_scale));
    font_title_bold_ = load_font_candidate(io, kBoldFonts, std::round(17.0f * font_scale));
    font_mono_ = load_font_candidate(io, kMonoFonts, std::round(14.0f * font_scale));
    io.FontGlobalScale = (fb_scale > 0.0f) ? (1.0f / fb_scale) : 1.0f;
}

void MainApp::apply_theme(float ui_scale) {
    ImGui::StyleColorsLight();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowPadding = ImVec2(10.0f, 10.0f);
    style.FramePadding = ImVec2(8.0f, 5.0f);
    style.ItemSpacing = ImVec2(8.0f, 6.0f);
    style.ItemInnerSpacing = ImVec2(6.0f, 5.0f);
    style.CellPadding = ImVec2(8.0f, 5.0f);
    style.ScrollbarSize = 12.0f;

    style.WindowRounding = 0.0f;
    style.ChildRounding = 5.0f;
    style.FrameRounding = 4.0f;
    style.TabRounding = 4.0f;
    style.PopupRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.ScrollbarRounding = 6.0f;

    style.WindowBorderSize = 0.0f;
    style.ChildBorderSize = 1.0f;
    style.FrameBorderSize = 1.0f;
    style.PopupBorderSize = 1.0f;
    style.TabBarBorderSize = 1.0f;
    style.TabBarOverlineSize = 3.0f;
    style.AntiAliasedLines = true;
    style.AntiAliasedFill = true;

    // Calm, matte desktop light palette (Windows / VS Code Light style, zero glare)
    ImVec4* c = style.Colors;
    c[ImGuiCol_WindowBg]             = ImVec4(0.898f, 0.914f, 0.941f, 1.00f);  // #E5E9F0 chrome
    c[ImGuiCol_ChildBg]              = ImVec4(0.961f, 0.969f, 0.980f, 1.00f);  // #F5F7FA matte panel
    c[ImGuiCol_PopupBg]              = ImVec4(1.000f, 1.000f, 1.000f, 1.00f);  // #FFFFFF
    c[ImGuiCol_Border]               = ImVec4(0.722f, 0.761f, 0.812f, 1.00f);  // #B8C2CF crisp border
    c[ImGuiCol_Separator]            = ImVec4(0.722f, 0.761f, 0.812f, 1.00f);  // #B8C2CF

    c[ImGuiCol_Text]                 = kTextPrimary;
    c[ImGuiCol_TextDisabled]         = kTextMuted;

    c[ImGuiCol_FrameBg]              = ImVec4(1.000f, 1.000f, 1.000f, 1.00f);  // #FFFFFF input
    c[ImGuiCol_FrameBgHovered]       = ImVec4(0.973f, 0.980f, 0.988f, 1.00f);  // #F8FAFC
    c[ImGuiCol_FrameBgActive]        = ImVec4(0.933f, 0.949f, 0.969f, 1.00f);  // #EEF2F7

    c[ImGuiCol_Button]               = ImVec4(0.886f, 0.906f, 0.933f, 1.00f);  // #E2E7EE tactile button
    c[ImGuiCol_ButtonHovered]        = ImVec4(0.831f, 0.863f, 0.902f, 1.00f);  // #D4DCE6
    c[ImGuiCol_ButtonActive]         = ImVec4(0.769f, 0.812f, 0.851f, 1.00f);  // #C4CFD9

    c[ImGuiCol_Header]               = ImVec4(0.875f, 0.898f, 0.933f, 1.00f);  // #DFE5EE
    c[ImGuiCol_HeaderHovered]        = ImVec4(0.824f, 0.855f, 0.902f, 1.00f);  // #D2DAE6
    c[ImGuiCol_HeaderActive]         = ImVec4(0.773f, 0.816f, 0.878f, 1.00f);  // #C5D0E0

    c[ImGuiCol_Tab]                  = ImVec4(0.863f, 0.886f, 0.922f, 1.00f);  // #DCE2EB
    c[ImGuiCol_TabHovered]           = ImVec4(0.914f, 0.933f, 0.961f, 1.00f);  // #E9EEF5
    c[ImGuiCol_TabSelected]          = ImVec4(0.961f, 0.969f, 0.980f, 1.00f);  // #F5F7FA merges with panel
    c[ImGuiCol_TabSelectedOverline]  = kAccentBlue;                             // #2563EB crisp accent
    c[ImGuiCol_TabDimmed]            = ImVec4(0.863f, 0.886f, 0.922f, 1.00f);
    c[ImGuiCol_TabDimmedSelected]    = ImVec4(0.941f, 0.953f, 0.969f, 1.00f);

    c[ImGuiCol_CheckMark]            = kAccentBlue;
    c[ImGuiCol_SliderGrab]           = kAccentBlue;
    c[ImGuiCol_SliderGrabActive]     = kAccentBlueHover;

    c[ImGuiCol_ScrollbarBg]          = ImVec4(0.933f, 0.949f, 0.969f, 1.00f);
    c[ImGuiCol_ScrollbarGrab]        = ImVec4(0.722f, 0.761f, 0.812f, 1.00f);
    c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.580f, 0.639f, 0.722f, 1.00f);
    c[ImGuiCol_ScrollbarGrabActive]  = ImVec4(0.392f, 0.455f, 0.545f, 1.00f);

    c[ImGuiCol_TableHeaderBg]        = ImVec4(0.898f, 0.914f, 0.941f, 1.00f);  // #E5E9F0
    c[ImGuiCol_TableBorderStrong]    = ImVec4(0.722f, 0.761f, 0.812f, 1.00f);
    c[ImGuiCol_TableBorderLight]     = ImVec4(0.831f, 0.863f, 0.902f, 1.00f);
    c[ImGuiCol_TableRowBg]           = ImVec4(1.000f, 1.000f, 1.000f, 1.00f);
    c[ImGuiCol_TableRowBgAlt]        = ImVec4(0.961f, 0.969f, 0.980f, 1.00f);  // #F5F7FA

    if (ui_scale > 0.0f && ui_scale != 1.0f) {
        style.ScaleAllSizes(ui_scale);
    }
}

void MainApp::tick() {
    engine_.tick();
    handle_auto_reconnect();
    handle_script_loop();
}

std::string MainApp::build_timestamp_slug() const {
    std::string ts = clock_.format_csv_timestamp();
    std::string out;
    out.reserve(ts.size());
    for (char c : ts) {
        if (std::isdigit(static_cast<unsigned char>(c))) {
            out.push_back(c);
        } else if (c == ' ') {
            out.push_back('_');
        }
    }
    return out.empty() ? "report" : out;
}

void MainApp::handle_auto_reconnect() {
    if (!auto_reconnect_ || !want_connected_ || last_connected_port_.empty()) return;
    const int64_t now = clock_.now_ms();
    if (now - last_reconnect_check_ms_ < 1000) return;
    last_reconnect_check_ms_ = now;

    auto current_ports = atplatform::enumerate_serial_ports();
    bool port_present = false;
    int found_idx = -1;
    for (size_t i = 0; i < current_ports.size(); ++i) {
        if (current_ports[i].name == last_connected_port_) {
            port_present = true;
            found_idx = static_cast<int>(i);
            break;
        }
    }

    if (serial_->is_open() && !port_present) {
        engine_.stop();
        serial_->close();
        log_sink_.log(atcore::LogLevel::Error,
                      "[AUTO-RECONNECT] Port lost: " + last_connected_port_ + ". Waiting...\n");
    } else if (!serial_->is_open() && port_present) {
        ports_ = std::move(current_ports);
        selected_port_idx_ = found_idx;
        if (serial_->open(last_connected_port_, last_connected_baud_)) {
            serial_->flush_rx();
            serial_->set_dtr(dtr_enabled_);
            serial_->set_rts(rts_enabled_);
            log_sink_.log(atcore::LogLevel::Rx,
                          "[AUTO-RECONNECT] Reconnected to " + last_connected_port_ + " @ " +
                              std::to_string(last_connected_baud_) + "\n");
        }
    }
}

void MainApp::handle_script_loop() {
    if (!script_loop_active_) return;
    const auto st = engine_.status();
    if (st == atcore::EngineStatus::Running || st == atcore::EngineStatus::WaitingInteractive) {
        return;
    }

    if (st == atcore::EngineStatus::Cancelled) {
        script_loop_active_ = false;
        return;
    }

    if (st == atcore::EngineStatus::Completed && script_report_ && script_report_->all_passed()) {
        ++script_loop_passed_;
    } else {
        ++script_loop_failed_;
    }

    if (script_loop_current_ < script_loop_total_ && serial_->is_open()) {
        auto parsed = atcore::parse_test_script(script_loop_source_, script_loop_base_dir_);
        if (parsed.ok) {
            ++script_loop_current_;
            script_report_ = std::make_shared<atcore::ScriptReport>();
            serial_->flush_rx();
            log_sink_.log(atcore::LogLevel::System,
                          "[SCRIPT LOOP] Starting iteration " + std::to_string(script_loop_current_) +
                              "/" + std::to_string(script_loop_total_) + "\n");
            engine_.start(atcore::make_test_script_workflow(std::move(parsed.script), script_report_, false));
            return;
        }
    }

    script_loop_active_ = false;
    if (script_loop_total_ > 1) {
        log_sink_.log(atcore::LogLevel::System,
                      "[SCRIPT BATCH] Done " + std::to_string(script_loop_current_) + "/" +
                          std::to_string(script_loop_total_) + " loops (" +
                          std::to_string(script_loop_passed_) + " passed, " +
                          std::to_string(script_loop_failed_) + " failed)\n");
    }
}

void MainApp::send_console_input() {
    if (console_input_.empty()) return;

    if (console_history_.empty() || console_history_.back() != console_input_) {
        console_history_.push_back(console_input_);
        if (console_history_.size() > 100) {
            console_history_.erase(console_history_.begin());
        }
    }
    console_history_pos_ = -1;
    console_history_draft_.clear();

    if (console_send_hex_) {
        auto bytes = atcore::parse_hex_bytes(console_input_);
        if (!bytes.has_value()) {
            log_sink_.log(atcore::LogLevel::Error,
                          "Invalid HEX input (use pairs like: 41 54 0D 0A or 1A)\n");
            return;
        }
        std::string label = "[HEX] " + atcore::format_hex_bytes(
            std::string_view(reinterpret_cast<const char*>(bytes->data()), bytes->size())) + "\n";
        engine_.send_bytes(*bytes, label);
    } else {
        engine_.send_raw(console_input_ + kLineEndingValues[console_line_ending_idx_]);
    }
    console_input_.clear();
}

std::string MainApp::generate_random_id() const {
    static std::random_device rd;
    static std::mt19937_64 gen(rd());
    static std::uniform_int_distribution<uint64_t> dist;
    char buf[17];
    std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(dist(gen)));
    return std::string(buf);
}

void MainApp::refresh_ports() {
    ports_ = atplatform::enumerate_serial_ports();
    selected_port_idx_ = -1;
    if (!ports_.empty()) {
        selected_port_idx_ = 0;
        for (size_t i = 0; i < ports_.size(); ++i) {
            const auto& d = ports_[i].description;
            if (d.find(" AT ") != std::string::npos || d.find(" at ") != std::string::npos) {
                selected_port_idx_ = static_cast<int>(i);
                break;
            }
            if (ports_[i].name == config_.port) {
                selected_port_idx_ = static_cast<int>(i);
            }
        }
    }
}

void MainApp::refresh_scripts() {
    script_presets_.clear();
    selected_script_idx_ = -1;

    std::vector<std::filesystem::path> dirs;
    if (!exe_dir_.empty()) {
        dirs.push_back(std::filesystem::path(exe_dir_) / "scripts");
    }
    dirs.emplace_back("scripts");
    dirs.emplace_back("examples");

    std::filesystem::path chosen_dir;
    for (const auto& d : dirs) {
        std::error_code ec;
        if (std::filesystem::exists(d, ec) && std::filesystem::is_directory(d, ec)) {
            chosen_dir = d;
            break;
        }
    }

    if (!chosen_dir.empty()) {
        std::error_code ec;
        for (const auto& entry : std::filesystem::directory_iterator(chosen_dir, ec)) {
            if (!entry.is_regular_file()) continue;
            const auto ext = entry.path().extension();
            if (ext == ".yaml" || ext == ".yml" || ext == ".atscript") {
                script_presets_.push_back({prettify_script_name(entry.path()), entry.path().string()});
            }
        }
        std::sort(script_presets_.begin(), script_presets_.end(),
                  [](const ScriptPreset& a, const ScriptPreset& b) {
                      return a.label < b.label;
                  });
    }

    if (!script_presets_.empty()) {
        selected_script_idx_ = 0;
        if (script_path_.empty() || !fs_.exists(script_path_)) {
            load_script_from_path(script_presets_[0].path);
        }
    }
}

void MainApp::load_script_from_path(const std::string& path) {
    if (engine_.status() == atcore::EngineStatus::Running ||
        engine_.status() == atcore::EngineStatus::WaitingInteractive) {
        engine_.stop();
    }
    auto data = fs_.read_text(path);
    if (data.has_value()) {
        script_path_ = path;
        script_text_ = std::move(*data);
        script_parse_error_.clear();
        script_report_ = std::make_shared<atcore::ScriptReport>();
    } else {
        script_parse_error_ = "Failed to open file: " + path;
    }
}

void MainApp::connect_selected() {
    if (selected_port_idx_ < 0 || selected_port_idx_ >= static_cast<int>(ports_.size())) {
        log_sink_.log(atcore::LogLevel::Error, "No serial port selected!\n");
        return;
    }
    const std::string port = ports_[selected_port_idx_].name;
    const int baud = kBaudRates[selected_baud_idx_];
    config_.port = port;
    config_.baudrate = baud;
    save_config();

    script_loop_active_ = false;
    engine_.stop();
    engine_.reset(true);
    mqtt_handle_->clear();

    if (serial_->open(port, baud)) {
        serial_->flush_rx();
        serial_->set_dtr(dtr_enabled_);
        serial_->set_rts(rts_enabled_);
        want_connected_ = true;
        last_connected_port_ = port;
        last_connected_baud_ = baud;
        last_reconnect_check_ms_ = clock_.now_ms();
        log_sink_.log(atcore::LogLevel::Rx, "Connected to " + port + " @ " + std::to_string(baud) + "\n");
    } else {
        want_connected_ = false;
        log_sink_.log(atcore::LogLevel::Error, "Connect Failed, please check serial port: " + port + "\n");
    }
}

void MainApp::disconnect() {
    want_connected_ = false;
    script_loop_active_ = false;
    engine_.stop();
    serial_->close();
    engine_.reset(true);
    mqtt_handle_->clear();
    log_sink_.log(atcore::LogLevel::System, "Disconnected.\n");
}

void MainApp::save_config() {
    atcore::save_xml_config(fs_, config_path_, config_);
}

void MainApp::render() {
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->Pos);
    ImGui::SetNextWindowSize(viewport->Size);

    constexpr ImGuiWindowFlags kRootFlags =
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

    ImGui::Begin("RootWindow", nullptr, kRootFlags);

    const float gap = ImGui::GetStyle().ItemSpacing.y;
    const float telemetry_bar_h = s(32.0f);
    const float status_bar_h = s(34.0f);

    render_connection_bar();

    const float body_h = std::max(s(160.0f), ImGui::GetContentRegionAvail().y - telemetry_bar_h - status_bar_h - gap * 2.0f);
    const float avail_w = ImGui::GetContentRegionAvail().x;
    const float splitter_w = s(8.0f);
    const float min_left = s(360.0f);
    const float min_right = s(300.0f);
    const float max_left = std::max(min_left, avail_w - min_right - splitter_w);
    float left_w = std::clamp(avail_w * left_panel_ratio_, min_left, max_left);

    ImGui::BeginChild("LeftPanel", ImVec2(left_w, body_h), ImGuiChildFlags_Borders);
    render_tabs();
    ImGui::EndChild();

    ImGui::SameLine(0.0f, 0.0f);
    ImGui::InvisibleButton("##splitter", ImVec2(splitter_w, body_h));
    if (ImGui::IsItemHovered() || ImGui::IsItemActive()) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
    }
    if (ImGui::IsItemActive() && avail_w > splitter_w) {
        left_w = std::clamp(left_w + ImGui::GetIO().MouseDelta.x, min_left, max_left);
        left_panel_ratio_ = left_w / avail_w;
    }
    ImGui::SameLine(0.0f, 0.0f);

    ImGui::BeginChild("RightPanel", ImVec2(0.0f, body_h), ImGuiChildFlags_Borders);
    render_console();
    ImGui::EndChild();

    render_telemetry_bar();
    render_status_bar();

    ImGui::End();
}

void MainApp::render_connection_bar() {
    const bool is_open = serial_->is_open();

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(s(10.0f), s(7.0f)));
    ImGui::BeginChild("TopBar", ImVec2(0.0f, s(50.0f)), ImGuiChildFlags_Borders,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    ImGui::AlignTextToFramePadding();
    if (font_title_bold_) ImGui::PushFont(font_title_bold_);
    ImGui::TextUnformatted("AT Command Test");
    if (font_title_bold_) ImGui::PopFont();

    ImGui::SameLine(0.0f, s(12.0f));
    ImGui::TextDisabled("Port");
    ImGui::SameLine();

    const bool running = (engine_.status() == atcore::EngineStatus::Running ||
                          engine_.status() == atcore::EngineStatus::WaitingInteractive);
    float right_controls_w = s(426.0f);
    if (is_open) right_controls_w += s(104.0f);
    if (running) right_controls_w += s(66.0f);
    const float port_w = std::max(s(120.0f), ImGui::GetContentRegionAvail().x - right_controls_w);
    ImGui::SetNextItemWidth(port_w);
    const char* port_preview = (selected_port_idx_ >= 0 && selected_port_idx_ < static_cast<int>(ports_.size()))
                                   ? ports_[selected_port_idx_].description.c_str()
                                   : "(No ports found)";
    if (ImGui::BeginCombo("##port_combo", port_preview)) {
        for (int i = 0; i < static_cast<int>(ports_.size()); ++i) {
            const bool selected = (i == selected_port_idx_);
            if (ImGui::Selectable(ports_[i].description.c_str(), selected)) {
                selected_port_idx_ = i;
                config_.port = ports_[i].name;
                save_config();
            }
            if (selected) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }

    ImGui::SameLine();
    if (ImGui::Button("Refresh")) {
        refresh_ports();
    }

    ImGui::SameLine();
    ImGui::TextDisabled("Baud");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(s(88.0f));
    if (ImGui::Combo("##baud_combo", &selected_baud_idx_, kBaudLabels.data(), static_cast<int>(kBaudLabels.size()))) {
        config_.baudrate = kBaudRates[selected_baud_idx_];
        save_config();
    }

    ImGui::SameLine();
    ImGui::Checkbox("Auto", &auto_reconnect_);
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) {
        ImGui::SetTooltip("Auto-reconnect when USB COM port resets or hot-plugs");
    }

    if (is_open) {
        ImGui::SameLine();
        if (ImGui::Checkbox("DTR", &dtr_enabled_)) {
            serial_->set_dtr(dtr_enabled_);
        }
        ImGui::SameLine();
        if (ImGui::Checkbox("RTS", &rts_enabled_)) {
            serial_->set_rts(rts_enabled_);
        }
    }

    ImGui::SameLine();
    if (!is_open) {
        if (styled_button("Connect", kAccentBlue, kAccentBlueHover, kAccentBlueAct, ImVec2(s(92.0f), 0.0f))) {
            connect_selected();
        }
    } else {
        if (styled_button("Disconnect", kDangerRed, kDangerRedHover, kDangerRedAct, ImVec2(s(92.0f), 0.0f))) {
            disconnect();
        }
    }

    if (running) {
        ImGui::SameLine();
        if (styled_button("Stop", kDangerRed, kDangerRedHover, kDangerRedAct, ImVec2(s(58.0f), 0.0f))) {
            script_loop_active_ = false;
            engine_.stop();
        }
    }

    ImGui::EndChild();
    ImGui::PopStyleVar();
}

void MainApp::render_tabs() {
    if (font_tab_bold_) ImGui::PushFont(font_tab_bold_);
    const bool open = ImGui::BeginTabBar("MainTabs", ImGuiTabBarFlags_FittingPolicyScroll);
    if (open) {
        auto tab_body = [&](const char* label, auto draw_fn) {
            if (ImGui::BeginTabItem(label)) {
                if (font_tab_bold_) ImGui::PopFont();
                ImGui::Spacing();
                draw_fn();
                if (font_tab_bold_) ImGui::PushFont(font_tab_bold_);
                ImGui::EndTabItem();
            }
        };

        tab_body("Scripts & Info", [this]() { render_tab_scripts_info(); });
        tab_body("Quick AT", [this]() { render_tab_quick_at(); });
        tab_body("Commands", [this]() { render_tab_commands(); });
        tab_body("SMS & Call", [this]() { render_tab_sms_call(); });
        tab_body("MQTT / MQTTS", [this]() { render_tab_mqtt(); });
        tab_body("About", [this]() { render_tab_about(); });

        ImGui::EndTabBar();
    }
    if (font_tab_bold_) ImGui::PopFont();
}

void MainApp::render_tab_scripts_info() {
    section_heading(font_tab_bold_, "Module Test Script");

    const char* preset_preview =
        (selected_script_idx_ >= 0 && selected_script_idx_ < static_cast<int>(script_presets_.size()))
            ? script_presets_[selected_script_idx_].label.c_str()
            : "(Select script)";

    ImGui::SetNextItemWidth(-s(82.0f));
    if (ImGui::BeginCombo("##script_preset", preset_preview)) {
        for (int i = 0; i < static_cast<int>(script_presets_.size()); ++i) {
            const bool selected = (i == selected_script_idx_);
            if (ImGui::Selectable(script_presets_[i].label.c_str(), selected)) {
                selected_script_idx_ = i;
                load_script_from_path(script_presets_[i].path);
                log_sink_.log(atcore::LogLevel::System, "Loaded preset: " + script_presets_[i].label + "\n");
            }
            if (selected) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    if (ImGui::Button("Refresh##scripts", ImVec2(-1.0f, 0.0f))) {
        refresh_scripts();
    }

    // File path row
    ImGui::SetNextItemWidth(-s(144.0f));
    ImGui::InputText("##script_file", &script_path_);
    ImGui::SameLine();
    if (ImGui::Button("Load", ImVec2(s(64.0f), 0.0f))) {
        load_script_from_path(script_path_);
        if (script_parse_error_.empty()) {
            log_sink_.log(atcore::LogLevel::System, "Loaded script: " + script_path_ + "\n");
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Save", ImVec2(s(64.0f), 0.0f))) {
        if (fs_.write_text(script_path_, script_text_)) {
            log_sink_.log(atcore::LogLevel::System, "Saved script: " + script_path_ + "\n");
        } else {
            script_parse_error_ = "Failed to save file: " + script_path_;
        }
    }

    // Action row
    if (styled_button("Run Script", kAccentBlue, kAccentBlueHover, kAccentBlueAct, ImVec2(s(100.0f), 0.0f))) {
        script_loop_active_ = false;
        engine_.stop();
        if (!serial_->is_open()) {
            script_parse_error_ = "Serial port is not connected. Please open a port first.";
            log_sink_.log(atcore::LogLevel::Error, "[SCRIPT] Serial port is not connected!\n");
        } else {
            const std::string base_dir = std::filesystem::path(script_path_).parent_path().string();
            auto parsed = atcore::parse_test_script(script_text_, base_dir);
            if (!parsed.ok) {
                script_parse_error_ = "Line " + std::to_string(parsed.error_line) + ": " + parsed.error;
                log_sink_.log(atcore::LogLevel::Error, "[SCRIPT PARSE] " + script_parse_error_ + "\n");
            } else {
                script_parse_error_.clear();
                script_loop_count_ = std::clamp(script_loop_count_, 1, 9999);
                script_loop_total_ = script_loop_count_;
                script_loop_current_ = 1;
                script_loop_passed_ = 0;
                script_loop_failed_ = 0;
                script_loop_source_ = script_text_;
                script_loop_base_dir_ = base_dir;
                script_loop_active_ = true;
                script_report_ = std::make_shared<atcore::ScriptReport>();
                serial_->flush_rx();
                engine_.start(atcore::make_test_script_workflow(std::move(parsed.script), script_report_, false));
            }
        }
    }
    ImGui::SameLine();
    if (styled_button("Stop##script", kDangerRed, kDangerRedHover, kDangerRedAct, ImVec2(s(62.0f), 0.0f))) {
        script_loop_active_ = false;
        engine_.stop();
    }
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("Loops");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(s(76.0f));
    if (ImGui::InputInt("##script_loops", &script_loop_count_)) {
        script_loop_count_ = std::clamp(script_loop_count_, 1, 9999);
    }
    if (script_loop_total_ > 1 && (script_loop_active_ || script_loop_current_ > 0)) {
        ImGui::SameLine();
        ImGui::TextColored(kAccentBlue, "Loop %d/%d (P:%d F:%d)",
                           script_loop_current_, script_loop_total_,
                           script_loop_passed_, script_loop_failed_);
    }

    if (!script_parse_error_.empty()) {
        ImGui::TextColored(kDangerRed, "%s", script_parse_error_.c_str());
    }

    // Responsive script editor + results table split
    const float avail_h = ImGui::GetContentRegionAvail().y;
    const float editor_h = std::clamp(avail_h * 0.42f, s(110.0f), s(220.0f));

    ImGui::PushStyleColor(ImGuiCol_FrameBg, kConsoleBg);
    if (font_mono_) ImGui::PushFont(font_mono_);
    ImGui::InputTextMultiline("##script_editor", &script_text_, ImVec2(-1.0f, editor_h));
    if (font_mono_) ImGui::PopFont();
    ImGui::PopStyleColor();

    // Export row
    const bool has_results = (script_report_ && !script_report_->results.empty());
    ImGui::SetNextItemWidth(-s(268.0f));
    ImGui::InputText("##export_path", &report_export_path_);
    ImGui::SameLine();
    if (ImGui::Button("IMEI Name", ImVec2(s(78.0f), 0.0f))) {
        const std::string& imei = engine_.device_info().module_imei;
        const std::string prefix = imei.empty() ? "report" : imei;
        report_export_path_ = prefix + "_" + build_timestamp_slug() + ".txt";
    }
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) {
        ImGui::SetTooltip("Auto-name report file using detected IMEI and timestamp");
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(!has_results);
    if (ImGui::Button("Export .txt", ImVec2(s(84.0f), 0.0f))) {
        if (fs_.write_text(report_export_path_, script_report_->format_text())) {
            log_sink_.log(atcore::LogLevel::System, "Report exported to " + report_export_path_ + "\n");
        } else {
            log_sink_.log(atcore::LogLevel::Error, "Failed to export report to " + report_export_path_ + "\n");
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Export .csv", ImVec2(s(84.0f), 0.0f))) {
        std::filesystem::path p(report_export_path_);
        if (p.extension() == ".txt") {
            p.replace_extension(".csv");
        } else if (p.extension() != ".csv") {
            p += ".csv";
        }
        const std::string csv_path = p.string();
        if (fs_.write_text(csv_path, script_report_->format_csv())) {
            log_sink_.log(atcore::LogLevel::System, "CSV exported to " + csv_path + "\n");
        } else {
            log_sink_.log(atcore::LogLevel::Error, "Failed to export CSV to " + csv_path + "\n");
        }
    }
    ImGui::EndDisabled();

    if (has_results) {
        ImGui::TextColored(kTextMuted, "Summary: %d passed, %d failed, %d skipped (%lld ms)",
                           script_report_->passed,
                           script_report_->failed,
                           script_report_->skipped,
                           static_cast<long long>(script_report_->total_duration_ms));

        constexpr ImGuiTableFlags kTableFlags =
            ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable;
        if (ImGui::BeginTable("ScriptResults", 5, kTableFlags, ImVec2(0.0f, 0.0f))) {
            ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_WidthFixed, s(26.0f));
            ImGui::TableSetupColumn("Step", ImGuiTableColumnFlags_WidthStretch, 0.24f);
            ImGui::TableSetupColumn("Status", ImGuiTableColumnFlags_WidthFixed, s(64.0f));
            ImGui::TableSetupColumn("Input", ImGuiTableColumnFlags_WidthStretch, 0.26f);
            ImGui::TableSetupColumn("Output", ImGuiTableColumnFlags_WidthStretch, 0.50f);
            ImGui::TableHeadersRow();

            for (const auto& r : script_report_->results) {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::Text("%d", r.index);

                ImGui::TableSetColumnIndex(1);
                ImGui::TextUnformatted(r.name.c_str());
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort) && !r.name.empty()) {
                    ImGui::SetTooltip("%s", r.name.c_str());
                }

                ImGui::TableSetColumnIndex(2);
                ImGui::TextColored(color_for_script_status(r.status), "%s", atcore::to_string(r.status));

                ImGui::TableSetColumnIndex(3);
                if (font_mono_) ImGui::PushFont(font_mono_);
                ImGui::TextUnformatted(r.command.c_str());
                if (font_mono_) ImGui::PopFont();
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort) && !r.command.empty()) {
                    ImGui::SetTooltip("%s", r.command.c_str());
                }

                ImGui::TableSetColumnIndex(4);
                std::string output_text;
                bool is_error = false;
                if (!r.error_message.empty()) {
                    output_text = r.error_message;
                    is_error = true;
                } else if (!r.printed_lines.empty()) {
                    for (size_t pi = 0; pi < r.printed_lines.size(); ++pi) {
                        if (pi > 0) output_text += " | ";
                        output_text += r.printed_lines[pi];
                    }
                } else if (!r.last_matched_line.empty()) {
                    output_text = r.last_matched_line;
                }

                const bool show_ms = (r.status != atcore::StepResultStatus::Pending &&
                                      r.status != atcore::StepResultStatus::Running);
                if (!output_text.empty()) {
                    if (is_error) {
                        ImGui::TextColored(kDangerRed, "%s", output_text.c_str());
                    } else {
                        ImGui::TextUnformatted(output_text.c_str());
                    }
                    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) {
                        if (show_ms) {
                            ImGui::SetTooltip("%s (%lld ms)", output_text.c_str(),
                                              static_cast<long long>(r.duration_ms));
                        } else {
                            ImGui::SetTooltip("%s", output_text.c_str());
                        }
                    }
                    if (show_ms) {
                        ImGui::SameLine(0.0f, 0.0f);
                        ImGui::TextColored(kTextMuted, " (%lld ms)", static_cast<long long>(r.duration_ms));
                    }
                } else if (show_ms) {
                    ImGui::TextColored(kTextMuted, "(%lld ms)", static_cast<long long>(r.duration_ms));
                }
            }
            ImGui::EndTable();
        }
    }
}

void MainApp::render_tab_quick_at() {
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6.0f, 4.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(6.0f, 5.0f));
    ImGui::BeginChild("QuickAtScroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None);

    if (ImGui::CollapsingHeader("Common / Most Useful", ImGuiTreeNodeFlags_DefaultOpen)) {
        render_quick_grid("QuickCommon", atcore::common_quick_commands(), engine_);
    }

    ImGui::Spacing();
    if (ImGui::CollapsingHeader("SIMCOM", ImGuiTreeNodeFlags_DefaultOpen)) {
        render_quick_grid("QuickSimcom", atcore::simcom_quick_commands(), engine_);
    }

    ImGui::Spacing();
    if (ImGui::CollapsingHeader("Quectel")) {
        render_quick_grid("QuickQuectel", atcore::quectel_quick_commands(), engine_);
    }

    ImGui::Spacing();
    if (ImGui::CollapsingHeader("LYNQ")) {
        render_quick_grid("QuickLynq", atcore::lynq_quick_commands(), engine_);
    }

    ImGui::Spacing();
    if (ImGui::CollapsingHeader("GNSS / HTTP / File System")) {
        render_quick_grid("QuickGnssHttpFs", atcore::gnss_http_fs_quick_commands(), engine_);
    }

    ImGui::EndChild();
    ImGui::PopStyleVar(2);
}

void MainApp::render_tab_commands() {
    const auto& catalog = atcore::builtin_at_commands();

    section_heading(font_tab_bold_, "AT Catalog");
    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::BeginCombo("##at_catalog", catalog[selected_catalog_idx_].cmd.data())) {
        for (int i = 0; i < static_cast<int>(catalog.size()); ++i) {
            const bool selected = (i == selected_catalog_idx_);
            if (ImGui::Selectable(catalog[i].cmd.data(), selected)) {
                selected_catalog_idx_ = i;
                custom_cmd_ = std::string(catalog[i].cmd);
            }
            if (selected) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }

    ImGui::TextWrapped("%s", catalog[selected_catalog_idx_].short_desc.data());

    if (font_mono_) ImGui::PushFont(font_mono_);
    ImGui::SetNextItemWidth(-s(78.0f));
    const bool enter = ImGui::InputText("##custom_cmd", &custom_cmd_, ImGuiInputTextFlags_EnterReturnsTrue);
    if (font_mono_) ImGui::PopFont();
    ImGui::SameLine();
    if (styled_button("Send", kAccentBlue, kAccentBlueHover, kAccentBlueAct, ImVec2(s(68.0f), 0.0f)) || enter) {
        engine_.send_raw(custom_cmd_ + "\r\n");
    }

    ImGui::Separator();
    section_heading(font_tab_bold_, "Saved Commands");

    // Compact scrollable list sized for small windows
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(s(6.0f), s(3.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(s(6.0f), s(4.0f)));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, kConsoleBg);
    ImGui::BeginChild("SavedCmdList", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
    for (size_t i = 0; i < atcore::kMaxUserCommands; ++i) {
        ImGui::PushID(static_cast<int>(i));
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%02zu", i + 1);
        ImGui::SameLine();
        if (font_mono_) ImGui::PushFont(font_mono_);
        ImGui::SetNextItemWidth(-s(66.0f));
        ImGui::InputText("##ucmd", &config_.user_commands[i]);
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            save_config();
        }
        if (font_mono_) ImGui::PopFont();
        ImGui::SameLine();
        if (ImGui::Button("Send", ImVec2(s(56.0f), 0.0f))) {
            engine_.send_raw(config_.user_commands[i] + "\r\n");
        }
        ImGui::PopID();
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
}

void MainApp::render_tab_sms_call() {
    if (ImGui::CollapsingHeader("SMS", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::InputText("Phone Number##sms", &sms_phone_);
        ImGui::InputTextMultiline("Message##sms", &sms_message_, ImVec2(-1.0f, 100.0f));
        if (styled_button("Send SMS", kAccentBlue, kAccentBlueHover, kAccentBlueAct, ImVec2(130.0f, 0.0f))) {
            engine_.start(atcore::make_send_sms_workflow({sms_phone_, sms_message_}));
        }
    }

    ImGui::Spacing();
    if (ImGui::CollapsingHeader("Voice Call", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::InputText("Phone Number##call", &call_phone_);
        if (styled_button("Call", kEmerald, kEmeraldHover, kEmeraldAct, ImVec2(110.0f, 0.0f))) {
            const std::string clean = atcore::sanitize_phone_number(call_phone_);
            engine_.send_raw("ATD" + clean + ";\r");
        }
        ImGui::SameLine();
        if (styled_button("Answer", kAccentBlue, kAccentBlueHover, kAccentBlueAct, ImVec2(110.0f, 0.0f))) {
            engine_.send_raw("ATA\r\n");
        }
        ImGui::SameLine();
        if (styled_button("Hang Up", kDangerRed, kDangerRedHover, kDangerRedAct, ImVec2(110.0f, 0.0f))) {
            engine_.send_raw("AT+CHUP\r\n");
        }
    }
}

void MainApp::render_tab_mqtt() {
    if (ImGui::CollapsingHeader("Server & Mode", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::Combo("Mode", &mqtt_mode_idx_, kMqttModes.data(), static_cast<int>(kMqttModes.size()))) {
            mqtt_port_ = (mqtt_mode_idx_ == 2) ? 8883 : 1883;
        }
        ImGui::InputText("IP / Domain##mqtt", &mqtt_broker_);
        ImGui::InputInt("Port##mqtt", &mqtt_port_);
    }

    if (mqtt_mode_idx_ == 2) {
        if (ImGui::CollapsingHeader("TLS Certificates", ImGuiTreeNodeFlags_DefaultOpen)) {
            if (ImGui::Checkbox("CA Root", &mqtt_use_ca_) && !mqtt_use_ca_) {
                mqtt_use_cert_ = false;
                mqtt_use_key_ = false;
            }
            ImGui::InputText("CA Path", &mqtt_ca_file_);
            if (ImGui::Checkbox("Client Cert", &mqtt_use_cert_)) {
                mqtt_use_key_ = mqtt_use_cert_;
            }
            ImGui::InputText("Cert Path", &mqtt_cert_file_);
            if (ImGui::Checkbox("Client Key", &mqtt_use_key_)) {
                mqtt_use_cert_ = mqtt_use_key_;
            }
            ImGui::InputText("Key Path", &mqtt_key_file_);
        }
    }

    if (ImGui::CollapsingHeader("Client Parameters", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SetNextItemWidth(-100.0f);
        ImGui::InputText("Device ID##mqtt", &mqtt_client_id_);
        ImGui::SameLine();
        if (ImGui::Button("Generate", ImVec2(90.0f, 0.0f))) {
            mqtt_client_id_ = generate_random_id();
        }
        ImGui::InputInt("Keep Alive (s)##mqtt", &mqtt_keep_alive_);
        ImGui::Checkbox("Clean Session##mqtt", &mqtt_clean_session_);
        ImGui::InputText("User##mqtt", &mqtt_user_);
        ImGui::InputText("Password##mqtt", &mqtt_pass_, ImGuiInputTextFlags_Password);
    }

    if (ImGui::CollapsingHeader("Last Will")) {
        ImGui::Checkbox("Will Flag##mqtt", &mqtt_will_flag_);
        if (mqtt_will_flag_) {
            ImGui::InputText("Will Topic##mqtt", &mqtt_will_topic_);
            ImGui::InputText("Will Message##mqtt", &mqtt_will_msg_);
            ImGui::Checkbox("Will Retained##mqtt", &mqtt_will_retained_);
        }
    }

    ImGui::Spacing();
    if (styled_button("Connect##mqtt", kAccentBlue, kAccentBlueHover, kAccentBlueAct, ImVec2(120.0f, 0.0f))) {
        if (mqtt_client_id_.empty()) mqtt_client_id_ = generate_random_id();
        mqtt_port_ = std::clamp(mqtt_port_, 1, 65535);
        mqtt_keep_alive_ = std::clamp(mqtt_keep_alive_, 5, 65535);
        atcore::MqttConfig cfg;
        cfg.broker = mqtt_broker_;
        cfg.port = static_cast<uint16_t>(mqtt_port_);
        cfg.client_id = mqtt_client_id_;
        cfg.keep_alive_sec = static_cast<uint16_t>(mqtt_keep_alive_);
        cfg.clean_session = mqtt_clean_session_;
        cfg.username = mqtt_user_;
        cfg.password = mqtt_pass_;
        cfg.will_flag = mqtt_will_flag_;
        cfg.will_topic = mqtt_will_topic_;
        cfg.will_message = mqtt_will_msg_;
        cfg.will_retained = mqtt_will_retained_;
        cfg.ca_file = mqtt_ca_file_;
        cfg.client_cert_file = mqtt_cert_file_;
        cfg.client_key_file = mqtt_key_file_;
        mqtt_handle_->clear();

        if (mqtt_mode_idx_ == 1) {
            cfg.mode = atcore::MqttMode::TcpRaw;
            engine_.start(atcore::make_mqtt_tcp_workflow(cfg, mqtt_handle_));
        } else if (mqtt_mode_idx_ == 0) {
            cfg.mode = atcore::MqttMode::AtPlain;
            engine_.start(atcore::make_mqtt_at_workflow(cfg, mqtt_handle_));
        } else {
            if (!mqtt_use_ca_) cfg.mode = atcore::MqttMode::AtTlsNoVerify;
            else if (!mqtt_use_cert_) cfg.mode = atcore::MqttMode::AtTlsServerAuth;
            else cfg.mode = atcore::MqttMode::AtTlsMutualAuth;
            engine_.start(atcore::make_mqtt_at_workflow(cfg, mqtt_handle_));
        }
    }
    ImGui::SameLine();
    if (styled_button("Stop##mqtt", kDangerRed, kDangerRedHover, kDangerRedAct, ImVec2(100.0f, 0.0f))) {
        engine_.stop();
    }

    ImGui::Spacing();
    if (ImGui::CollapsingHeader("Subscribe & Publish", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::InputText("Sub Topic##mqtt", &mqtt_sub_topic_);
        if (ImGui::Button("Subscribe##mqtt", ImVec2(110.0f, 0.0f)) && !mqtt_sub_topic_.empty()) {
            mqtt_handle_->queue_subscribe({mqtt_sub_topic_, 1});
        }
        ImGui::InputText("Pub Topic##mqtt", &mqtt_pub_topic_);
        ImGui::InputTextMultiline("Message##mqtt", &mqtt_pub_msg_, ImVec2(-1.0f, 60.0f));
        ImGui::SetNextItemWidth(74.0f);
        ImGui::Combo("QoS##mqtt", &mqtt_pub_qos_idx_, kQosLabels.data(), static_cast<int>(kQosLabels.size()));
        ImGui::SameLine();
        ImGui::Checkbox("Retained##mqtt", &mqtt_pub_retained_);
        ImGui::SameLine();
        if (styled_button("Publish##mqtt", kEmerald, kEmeraldHover, kEmeraldAct, ImVec2(110.0f, 0.0f)) &&
            !mqtt_pub_topic_.empty()) {
            mqtt_handle_->queue_publish(
                {mqtt_pub_topic_, mqtt_pub_msg_, static_cast<uint8_t>(mqtt_pub_qos_idx_), mqtt_pub_retained_});
        }
    }
}

void MainApp::render_tab_about() {
    section_heading(font_title_bold_, "AT Command Test v2.0");
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::TextWrapped("Lightweight AT command & cellular modem testing utility.");
    ImGui::Spacing();
    ImGui::BulletText("Serial Console with live TX/RX log & text selection");
    ImGui::BulletText("Automated AT test scripts with step results & .txt / .csv export");
    ImGui::BulletText("Quick AT presets, command catalog & saved command slots");
    ImGui::BulletText("SMS & Voice Call testing");
    ImGui::BulletText("MQTT / TCP-MQTT / MQTTS with TLS certificate support");
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::TextColored(kTextMuted, "Copyright (c) 2026 TDLOGY / Linh Kien Thu Duc. All rights reserved.");
    ImGui::TextColored(kAccentBlue, "linhkienthuduc.com  |  tdlogy.com");
}

bool MainApp::has_console_selection() const {
    const int n = static_cast<int>(filtered_console_indices_.size());
    if (n <= 0) return false;
    if (console_sel_anchor_.line < 0 || console_sel_cursor_.line < 0) return false;
    if (console_sel_anchor_.line >= n || console_sel_cursor_.line >= n) return false;
    return console_sel_anchor_.line != console_sel_cursor_.line ||
           console_sel_anchor_.col != console_sel_cursor_.col;
}

void MainApp::clear_console_selection() {
    console_selecting_ = false;
    console_sel_anchor_ = {-1, 0};
    console_sel_cursor_ = {-1, 0};
}

std::string MainApp::format_visible_line(int visible_idx) const {
    if (visible_idx < 0 || visible_idx >= static_cast<int>(filtered_console_indices_.size())) {
        return {};
    }
    const int raw_idx = filtered_console_indices_[visible_idx];
    if (raw_idx < 0 || raw_idx >= static_cast<int>(cached_console_lines_.size())) {
        return {};
    }
    return format_console_line_text(cached_console_lines_[raw_idx], console_timestamps_, console_hex_view_);
}

void MainApp::rebuild_filtered_console() {
    filtered_console_indices_.clear();
    filtered_console_indices_.reserve(cached_console_lines_.size());
    for (int i = 0; i < static_cast<int>(cached_console_lines_.size()); ++i) {
        const auto& line = cached_console_lines_[i];
        bool level_ok = true;
        switch (line.level) {
            case atcore::LogLevel::Tx:
                level_ok = console_show_tx_;
                break;
            case atcore::LogLevel::Rx:
                level_ok = console_show_rx_;
                break;
            case atcore::LogLevel::Error:
                level_ok = console_show_err_;
                break;
            case atcore::LogLevel::Info:
            case atcore::LogLevel::System:
            case atcore::LogLevel::Highlight:
                level_ok = console_show_sys_;
                break;
        }
        if (!level_ok) continue;
        if (!console_filter_.empty() && !contains_icase(line.text, console_filter_)) {
            continue;
        }
        filtered_console_indices_.push_back(i);
    }
}

std::string MainApp::get_console_selected_text() const {
    if (!has_console_selection()) return {};

    ConsolePos start = console_sel_anchor_;
    ConsolePos end = console_sel_cursor_;
    if (start.line > end.line || (start.line == end.line && start.col > end.col)) {
        std::swap(start, end);
    }

    const int n = static_cast<int>(filtered_console_indices_.size());
    start.line = std::clamp(start.line, 0, n - 1);
    end.line = std::clamp(end.line, 0, n - 1);

    std::ostringstream oss;
    for (int i = start.line; i <= end.line; ++i) {
        const std::string line = format_visible_line(i);
        const size_t c_from = (i == start.line) ? std::min(start.col, line.size()) : 0;
        const size_t c_to = (i == end.line) ? std::min(end.col, line.size()) : line.size();
        if (c_to > c_from) {
            oss << line.substr(c_from, c_to - c_from);
        }
        if (i < end.line) {
            oss << '\n';
        }
    }
    return oss.str();
}

void MainApp::render_console() {
    // Row 1: Title + Actions
    if (font_tab_bold_) ImGui::PushFont(font_tab_bold_);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Serial Console");
    if (font_tab_bold_) ImGui::PopFont();

    ImGui::SameLine(0.0f, s(10.0f));
    if (ImGui::Button("Clear")) {
        log_sink_.clear();
        clear_console_selection();
    }
    ImGui::SameLine();
    const bool has_sel = has_console_selection();
    ImGui::BeginDisabled(!has_sel);
    if (ImGui::Button("Copy")) {
        const std::string text = get_console_selected_text();
        if (!text.empty()) {
            SDL_SetClipboardText(text.c_str());
        }
    }
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled | ImGuiHoveredFlags_DelayShort)) {
        ImGui::SetTooltip("%s", has_sel ? "Copy selected text (Ctrl+C)" : "Drag in console to select text (Ctrl+C)");
    }
    ImGui::SameLine();
    if (ImGui::Button("Save Log")) {
        const std::string path = "console_" + build_timestamp_slug() + ".log";
        if (fs_.write_text(path, log_sink_.copy_all(true))) {
            log_sink_.log(atcore::LogLevel::System, "Console log saved to " + path + "\n");
        } else {
            log_sink_.log(atcore::LogLevel::Error, "Failed to save console log to " + path + "\n");
        }
    }
    ImGui::SameLine();
    ImGui::Checkbox("Auto-scroll", &console_auto_scroll_);
    ImGui::SameLine();
    if (ImGui::Checkbox("Time", &console_timestamps_)) {
        clear_console_selection();
    }
    ImGui::SameLine();
    if (ImGui::Checkbox("HEX", &console_hex_view_)) {
        clear_console_selection();
    }

    // Row 2: Search & Level Filter
    bool filter_changed = false;
    const float filter_checks_w = s(226.0f);
    const float search_w = std::max(s(80.0f), ImGui::GetContentRegionAvail().x - filter_checks_w);
    ImGui::SetNextItemWidth(search_w);
    if (ImGui::InputTextWithHint("##console_filter", "Search log...", &console_filter_)) {
        filter_changed = true;
    }
    if (!console_filter_.empty()) {
        ImGui::SameLine(0.0f, s(2.0f));
        if (ImGui::SmallButton("X##clr_filter")) {
            console_filter_.clear();
            filter_changed = true;
        }
    }
    ImGui::SameLine();
    if (ImGui::Checkbox("TX", &console_show_tx_)) filter_changed = true;
    ImGui::SameLine();
    if (ImGui::Checkbox("RX", &console_show_rx_)) filter_changed = true;
    ImGui::SameLine();
    if (ImGui::Checkbox("ERR", &console_show_err_)) filter_changed = true;
    ImGui::SameLine();
    if (ImGui::Checkbox("SYS", &console_show_sys_)) filter_changed = true;

    const float quick_send_h = s(32.0f);
    const float console_h = std::max(s(80.0f), ImGui::GetContentRegionAvail().y - quick_send_h - ImGui::GetStyle().ItemSpacing.y);

    ImGui::PushStyleColor(ImGuiCol_ChildBg, kConsoleBg);
    ImGui::BeginChild("ConsoleScroll", ImVec2(0.0f, console_h), ImGuiChildFlags_Borders,
                      ImGuiWindowFlags_HorizontalScrollbar);

    if (font_mono_) ImGui::PushFont(font_mono_);
    const uint64_t prev_version = cached_console_version_;
    const uint64_t prev_trim = cached_console_trim_offset_;
    log_sink_.snapshot_if_changed(cached_console_version_, cached_console_trim_offset_, cached_console_lines_);
    const bool has_new_lines = (cached_console_version_ != prev_version);

    if (has_new_lines || filter_changed) {
        rebuild_filtered_console();
        if (filter_changed) {
            clear_console_selection();
        }
    }

    if (cached_console_trim_offset_ != prev_trim) {
        if (cached_console_trim_offset_ > prev_trim && console_filter_.empty() &&
            console_show_tx_ && console_show_rx_ && console_show_err_ && console_show_sys_) {
            const int dropped = static_cast<int>(cached_console_trim_offset_ - prev_trim);
            if (console_sel_anchor_.line >= 0) console_sel_anchor_.line -= dropped;
            if (console_sel_cursor_.line >= 0) console_sel_cursor_.line -= dropped;
            if (console_sel_anchor_.line < 0 || console_sel_cursor_.line < 0) {
                clear_console_selection();
            }
        } else {
            clear_console_selection();
        }
    }

    const int num_lines = static_cast<int>(filtered_console_indices_.size());
    const float line_h = ImGui::GetTextLineHeightWithSpacing();
    const float text_h = ImGui::GetTextLineHeight();
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 win_pos = ImGui::GetWindowPos();
    const ImVec2 win_size = ImGui::GetWindowSize();
    const float sb_size = ImGui::GetStyle().ScrollbarSize;
    const ImVec2 text_area_min = win_pos;
    const ImVec2 text_area_max(win_pos.x + std::max(0.0f, win_size.x - sb_size),
                               win_pos.y + std::max(0.0f, win_size.y - sb_size));

    auto hit_test_mouse = [&](const ImVec2& mouse_pos) -> ConsolePos {
        if (num_lines <= 0) return {-1, 0};
        if (mouse_pos.y < origin.y) return {0, 0};
        int line_idx = static_cast<int>(std::floor((mouse_pos.y - origin.y) / line_h));
        if (line_idx >= num_lines) {
            const std::string last = format_visible_line(num_lines - 1);
            return {num_lines - 1, last.size()};
        }
        line_idx = std::clamp(line_idx, 0, num_lines - 1);
        const std::string rendered = format_visible_line(line_idx);
        const size_t col = utf8_char_offset_at_x(rendered, mouse_pos.x - origin.x);
        return {line_idx, col};
    };

    const ImGuiIO& io = ImGui::GetIO();
    const bool hovering_text =
        ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) &&
        ImGui::IsMouseHoveringRect(text_area_min, text_area_max, false);

    if (hovering_text && num_lines > 0) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_TextInput);
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            ImGui::SetWindowFocus();
            const ConsolePos pos = hit_test_mouse(io.MousePos);
            if (io.MouseClickedCount[0] >= 3 && pos.line >= 0) {
                const std::string rendered = format_visible_line(pos.line);
                console_sel_anchor_ = {pos.line, 0};
                console_sel_cursor_ = {pos.line, rendered.size()};
                console_selecting_ = false;
            } else if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && pos.line >= 0) {
                const std::string rendered = format_visible_line(pos.line);
                auto [w_start, w_end] = word_bounds_at(rendered, pos.col);
                console_sel_anchor_ = {pos.line, w_start};
                console_sel_cursor_ = {pos.line, w_end};
                console_selecting_ = false;
            } else if (io.KeyShift && console_sel_anchor_.line >= 0) {
                console_sel_cursor_ = pos;
                console_selecting_ = true;
            } else {
                console_sel_anchor_ = pos;
                console_sel_cursor_ = pos;
                console_selecting_ = true;
            }
        }
    }

    if (console_selecting_) {
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left) && num_lines > 0) {
            console_sel_cursor_ = hit_test_mouse(io.MousePos);
            const float scroll_margin = s(14.0f);
            const float scroll_speed = line_h * 0.6f;
            if (io.MousePos.y < text_area_min.y + scroll_margin) {
                ImGui::SetScrollY(std::max(0.0f, ImGui::GetScrollY() - scroll_speed));
            } else if (io.MousePos.y > text_area_max.y - scroll_margin) {
                ImGui::SetScrollY(std::min(ImGui::GetScrollMaxY(), ImGui::GetScrollY() + scroll_speed));
            }
        } else {
            console_selecting_ = false;
        }
    }

    if (ImGui::IsWindowFocused()) {
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_C, false) && has_console_selection()) {
            const std::string text = get_console_selected_text();
            if (!text.empty()) {
                SDL_SetClipboardText(text.c_str());
            }
        }
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_A, false) && num_lines > 0) {
            const std::string last = format_visible_line(num_lines - 1);
            console_sel_anchor_ = {0, 0};
            console_sel_cursor_ = {num_lines - 1, last.size()};
            console_selecting_ = false;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            clear_console_selection();
        }
    }

    if (ImGui::BeginPopupContextWindow("ConsoleContextMenu")) {
        if (ImGui::MenuItem("Copy", "Ctrl+C", false, has_console_selection())) {
            const std::string text = get_console_selected_text();
            if (!text.empty()) {
                SDL_SetClipboardText(text.c_str());
            }
        }
        if (ImGui::MenuItem("Select All", "Ctrl+A", false, num_lines > 0)) {
            const std::string last = format_visible_line(num_lines - 1);
            console_sel_anchor_ = {0, 0};
            console_sel_cursor_ = {num_lines - 1, last.size()};
            console_selecting_ = false;
        }
        if (ImGui::MenuItem("Copy All", nullptr, false, !cached_console_lines_.empty())) {
            const std::string text = log_sink_.copy_all(console_timestamps_);
            SDL_SetClipboardText(text.c_str());
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Clear")) {
            log_sink_.clear();
            clear_console_selection();
        }
        ImGui::EndPopup();
    }

    const bool draw_sel = has_console_selection();
    ConsolePos sel_start = console_sel_anchor_;
    ConsolePos sel_end = console_sel_cursor_;
    if (draw_sel && (sel_start.line > sel_end.line ||
                     (sel_start.line == sel_end.line && sel_start.col > sel_end.col))) {
        std::swap(sel_start, sel_end);
    }

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    constexpr ImU32 kSelectionFill = IM_COL32(37, 99, 235, 64);

    ImGuiListClipper clipper;
    clipper.Begin(num_lines, line_h);
    while (clipper.Step()) {
        for (int idx = clipper.DisplayStart; idx < clipper.DisplayEnd; ++idx) {
            const auto& line = cached_console_lines_[filtered_console_indices_[idx]];
            const std::string body = console_hex_view_ ? atcore::format_hex_bytes(line.text) : line.text;
            if (draw_sel && idx >= sel_start.line && idx <= sel_end.line) {
                const std::string rendered = console_timestamps_
                    ? ("[" + line.timestamp + "] " + body)
                    : body;
                const size_t c_from = (idx == sel_start.line) ? std::min(sel_start.col, rendered.size()) : 0;
                const size_t c_to = (idx == sel_end.line) ? std::min(sel_end.col, rendered.size()) : rendered.size();
                const float row_y = ImGui::GetCursorScreenPos().y;
                const float x1 = origin.x + (c_from > 0 ? ImGui::CalcTextSize(rendered.c_str(), rendered.c_str() + c_from).x : 0.0f);
                float x2 = origin.x + (c_to > 0 ? ImGui::CalcTextSize(rendered.c_str(), rendered.c_str() + c_to).x : 0.0f);
                if (idx < sel_end.line && c_to == rendered.size()) {
                    x2 += s(6.0f);
                }
                if (x2 > x1) {
                    draw_list->AddRectFilled(ImVec2(x1, row_y), ImVec2(x2, row_y + text_h), kSelectionFill);
                }
            }
            if (console_timestamps_) {
                ImGui::TextDisabled("[%s] ", line.timestamp.c_str());
                ImGui::SameLine(0.0f, 0.0f);
            }
            ImGui::PushStyleColor(ImGuiCol_Text, color_for_level(line.level));
            ImGui::TextUnformatted(body.c_str());
            ImGui::PopStyleColor();
        }
    }

    if (console_auto_scroll_ && has_new_lines && !console_selecting_ &&
        ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - s(40.0f)) {
        ImGui::SetScrollHereY(1.0f);
    }
    if (font_mono_) ImGui::PopFont();

    ImGui::EndChild();
    ImGui::PopStyleColor();

    // Quick Send Bar with Command History (Up/Down) & HEX Send
    auto history_cb = [](ImGuiInputTextCallbackData* data) -> int {
        auto* self = static_cast<MainApp*>(data->UserData);
        if (!self || self->console_history_.empty()) return 0;
        if (data->EventFlag == ImGuiInputTextFlags_CallbackHistory) {
            const int prev_pos = self->console_history_pos_;
            if (data->EventKey == ImGuiKey_UpArrow) {
                if (self->console_history_pos_ == -1) {
                    self->console_history_draft_.assign(data->Buf, static_cast<size_t>(data->BufTextLen));
                    self->console_history_pos_ = static_cast<int>(self->console_history_.size()) - 1;
                } else if (self->console_history_pos_ > 0) {
                    --self->console_history_pos_;
                }
            } else if (data->EventKey == ImGuiKey_DownArrow) {
                if (self->console_history_pos_ != -1) {
                    ++self->console_history_pos_;
                    if (self->console_history_pos_ >= static_cast<int>(self->console_history_.size())) {
                        self->console_history_pos_ = -1;
                    }
                }
            }
            if (prev_pos != self->console_history_pos_) {
                const std::string& replacement = (self->console_history_pos_ >= 0)
                    ? self->console_history_[self->console_history_pos_]
                    : self->console_history_draft_;
                data->DeleteChars(0, data->BufTextLen);
                data->InsertChars(0, replacement.c_str());
            }
        }
        return 0;
    };

    const float send_controls_w = s(194.0f);
    const float input_w = std::max(s(80.0f), ImGui::GetContentRegionAvail().x - send_controls_w);
    if (font_mono_) ImGui::PushFont(font_mono_);
    ImGui::SetNextItemWidth(input_w);
    const char* hint = console_send_hex_
        ? "HEX bytes (e.g. 41 54 0D 0A or 1A)"
        : "Send AT command (Enter, Up/Down history)...";
    const bool enter_pressed = ImGui::InputTextWithHint(
        "##console_quick_send",
        hint,
        &console_input_,
        ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CallbackHistory,
        history_cb,
        this);
    if (font_mono_) ImGui::PopFont();

    ImGui::SameLine();
    ImGui::BeginDisabled(console_send_hex_);
    ImGui::SetNextItemWidth(s(64.0f));
    ImGui::Combo("##line_end", &console_line_ending_idx_, kLineEndingLabels.data(),
                 static_cast<int>(kLineEndingLabels.size()));
    ImGui::EndDisabled();

    ImGui::SameLine();
    ImGui::Checkbox("HEX##send", &console_send_hex_);
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) {
        ImGui::SetTooltip("Send raw HEX bytes (e.g. 1A for Ctrl+Z)");
    }

    ImGui::SameLine();
    const bool send_clicked = styled_button("Send##console", kAccentBlue, kAccentBlueHover, kAccentBlueAct,
                                            ImVec2(s(58.0f), 0.0f));
    if (enter_pressed || send_clicked) {
        send_console_input();
        if (enter_pressed) {
            ImGui::SetKeyboardFocusHere(-4);
        }
    }
}

void MainApp::render_telemetry_bar() {
    const auto& info = engine_.device_info();

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(s(10.0f), s(5.0f)));
    ImGui::BeginChild("TelemetryBar", ImVec2(0.0f, s(32.0f)), ImGuiChildFlags_Borders,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    // Mini 4-bar visual signal meter
    const int bars = !info.csq_valid ? 0
                   : (info.csq >= 20 ? 4 : (info.csq >= 14 ? 3 : (info.csq >= 8 ? 2 : (info.csq > 0 ? 1 : 0))));
    const ImVec2 bar_origin = ImGui::GetCursorScreenPos();
    const float bar_w = s(4.0f);
    const float bar_gap = s(2.0f);
    const float max_h = s(14.0f);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImU32 active_col = (bars >= 3) ? IM_COL32(5, 150, 105, 255)
                           : (bars == 2 ? IM_COL32(180, 83, 9, 255) : IM_COL32(220, 38, 38, 255));
    const ImU32 inactive_col = IM_COL32(203, 213, 225, 255);
    for (int b = 0; b < 4; ++b) {
        const float h = max_h * (0.35f + 0.216f * static_cast<float>(b));
        const float x0 = bar_origin.x + static_cast<float>(b) * (bar_w + bar_gap);
        const float y1 = bar_origin.y + max_h + s(2.0f);
        dl->AddRectFilled(ImVec2(x0, y1 - h), ImVec2(x0 + bar_w, y1),
                          (b < bars) ? active_col : inactive_col, 1.0f);
    }
    ImGui::Dummy(ImVec2(4.0f * (bar_w + bar_gap) + s(4.0f), max_h + s(2.0f)));
    ImGui::SameLine(0.0f, s(4.0f));

    if (info.csq_valid) {
        const int dbm = -113 + info.csq * 2;
        ImGui::TextColored(bars >= 2 ? kEmerald : kDangerRed, "CSQ %d (%d dBm)", info.csq, dbm);
    } else {
        ImGui::TextDisabled("CSQ --");
    }

    ImGui::SameLine(0.0f, s(12.0f));
    ImGui::TextDisabled("|");
    ImGui::SameLine(0.0f, s(12.0f));
    const bool sim_ready = (info.sim_status == "READY");
    ImGui::TextColored(sim_ready ? kEmerald : kTextMuted, "SIM: %s",
                       info.sim_status.empty() ? "-" : info.sim_status.c_str());

    ImGui::SameLine(0.0f, s(12.0f));
    ImGui::TextDisabled("|");
    ImGui::SameLine(0.0f, s(12.0f));
    if (!info.operator_name.empty() || !info.rat.empty()) {
        ImGui::Text("Net: %s%s%s",
                    info.operator_name.empty() ? "-" : info.operator_name.c_str(),
                    info.rat.empty() ? "" : " (",
                    info.rat.empty() ? "" : (info.rat + ")").c_str());
    } else {
        ImGui::TextDisabled("Net: -");
    }

    ImGui::SameLine(0.0f, s(12.0f));
    ImGui::TextDisabled("|");
    ImGui::SameLine(0.0f, s(12.0f));
    ImGui::TextDisabled("IMEI: %s", info.module_imei.empty() ? "-" : info.module_imei.c_str());

    ImGui::SameLine(0.0f, s(12.0f));
    ImGui::TextDisabled("|");
    ImGui::SameLine(0.0f, s(12.0f));
    ImGui::TextDisabled("IP: %s", info.ip_address.empty() ? "-" : info.ip_address.c_str());

    ImGui::EndChild();
    ImGui::PopStyleVar();
}

void MainApp::render_status_bar() {
    const auto& info = engine_.device_info();
    const bool is_open = serial_->is_open();
    const std::string wf = engine_.active_workflow_name();
    const std::string step = engine_.current_step_id();

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(s(10.0f), s(6.0f)));
    ImGui::BeginChild("StatusBar", ImVec2(0.0f, s(36.0f)), ImGuiChildFlags_Borders,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(is_open ? kEmerald : kTextMuted, "%s", is_open ? "● Connected" : "○ Disconnected");
    ImGui::SameLine();
    ImGui::TextDisabled("  |  Mfr: %s  |  Model: %s  |  Activity: %s%s%s",
                        info.manufacturer_name.empty() ? atcore::to_string(info.manufacturer) : info.manufacturer_name.c_str(),
                        info.model.empty() ? "-" : info.model.c_str(),
                        atcore::to_string(engine_.status()),
                        wf.empty() ? "" : (" [" + wf + "]").c_str(),
                        step.empty() ? "" : (" (" + step + ")").c_str());
    ImGui::EndChild();
    ImGui::PopStyleVar();
}

}  // namespace atui
