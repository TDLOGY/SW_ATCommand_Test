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
    }
    ++version_;
}

void GuiLogSink::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    lines_.clear();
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

void GuiLogSink::snapshot_if_changed(uint64_t& seen_version, std::vector<ConsoleLine>& out) const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (seen_version != version_) {
        out = lines_;
        seen_version = version_;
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

    engine_.stop();
    engine_.reset(true);
    mqtt_handle_->clear();

    if (serial_->open(port, baud)) {
        serial_->flush_rx();
        log_sink_.log(atcore::LogLevel::Rx, "Connected to " + port + " @ " + std::to_string(baud) + "\n");
    } else {
        log_sink_.log(atcore::LogLevel::Error, "Connect Failed, please check serial port: " + port + "\n");
    }
}

void MainApp::disconnect() {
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
    const float status_bar_h = s(36.0f);

    render_connection_bar();

    const float body_h = std::max(s(160.0f), ImGui::GetContentRegionAvail().y - status_bar_h - gap);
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

    ImGui::SameLine(0.0f, s(14.0f));
    ImGui::TextDisabled("Port");
    ImGui::SameLine();

    const bool running = (engine_.status() == atcore::EngineStatus::Running ||
                          engine_.status() == atcore::EngineStatus::WaitingInteractive);
    const float right_controls_w = s(running ? 430.0f : 362.0f);
    const float port_w = std::max(s(140.0f), ImGui::GetContentRegionAvail().x - right_controls_w);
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
    ImGui::SetNextItemWidth(s(92.0f));
    if (ImGui::Combo("##baud_combo", &selected_baud_idx_, kBaudLabels.data(), static_cast<int>(kBaudLabels.size()))) {
        config_.baudrate = kBaudRates[selected_baud_idx_];
        save_config();
    }

    ImGui::SameLine();
    if (!is_open) {
        if (styled_button("Connect", kAccentBlue, kAccentBlueHover, kAccentBlueAct, ImVec2(s(96.0f), 0.0f))) {
            connect_selected();
        }
    } else {
        if (styled_button("Disconnect", kDangerRed, kDangerRedHover, kDangerRedAct, ImVec2(s(96.0f), 0.0f))) {
            disconnect();
        }
    }

    if (running) {
        ImGui::SameLine();
        if (styled_button("Stop", kDangerRed, kDangerRedHover, kDangerRedAct, ImVec2(s(60.0f), 0.0f))) {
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
    if (styled_button("Run Script", kAccentBlue, kAccentBlueHover, kAccentBlueAct, ImVec2(s(110.0f), 0.0f))) {
        engine_.stop();
        const std::string base_dir = std::filesystem::path(script_path_).parent_path().string();
        auto parsed = atcore::parse_test_script(script_text_, base_dir);
        if (!parsed.ok) {
            script_parse_error_ = "Line " + std::to_string(parsed.error_line) + ": " + parsed.error;
            log_sink_.log(atcore::LogLevel::Error, "[SCRIPT PARSE] " + script_parse_error_ + "\n");
        } else {
            script_parse_error_.clear();
            script_report_ = std::make_shared<atcore::ScriptReport>();
            if (serial_->is_open()) {
                serial_->flush_rx();
            }
            engine_.start(atcore::make_test_script_workflow(std::move(parsed.script), script_report_));
        }
    }
    ImGui::SameLine();
    if (styled_button("Stop##script", kDangerRed, kDangerRedHover, kDangerRedAct, ImVec2(s(68.0f), 0.0f))) {
        engine_.stop();
    }
    ImGui::SameLine();
    if (ImGui::Button("Print Report")) {
        if (script_report_ && !script_report_->results.empty()) {
            log_sink_.log(atcore::LogLevel::Highlight, "\n" + script_report_->format_text());
        }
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
    ImGui::SetNextItemWidth(-s(186.0f));
    ImGui::InputText("##export_path", &report_export_path_);
    ImGui::SameLine();
    if (ImGui::Button("Export .txt", ImVec2(s(85.0f), 0.0f))) {
        if (script_report_ && fs_.write_text(report_export_path_, script_report_->format_text())) {
            log_sink_.log(atcore::LogLevel::System, "Report exported to " + report_export_path_ + "\n");
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Export .csv", ImVec2(s(85.0f), 0.0f))) {
        const std::string csv_path = report_export_path_ + ".csv";
        if (script_report_ && fs_.write_text(csv_path, script_report_->format_csv())) {
            log_sink_.log(atcore::LogLevel::System, "CSV exported to " + csv_path + "\n");
        }
    }

    if (script_report_ && !script_report_->results.empty()) {
        ImGui::TextColored(kTextMuted, "Summary: %d passed, %d failed, %d skipped (%lld ms)",
                           script_report_->passed,
                           script_report_->failed,
                           script_report_->skipped,
                           static_cast<long long>(script_report_->total_duration_ms));

        constexpr ImGuiTableFlags kTableFlags =
            ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable;
        if (ImGui::BeginTable("ScriptResults", 5, kTableFlags, ImVec2(0.0f, 0.0f))) {
            ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_WidthFixed, 28.0f);
            ImGui::TableSetupColumn("Step", ImGuiTableColumnFlags_WidthStretch, 0.36f);
            ImGui::TableSetupColumn("Status", ImGuiTableColumnFlags_WidthFixed, 70.0f);
            ImGui::TableSetupColumn("ms", ImGuiTableColumnFlags_WidthFixed, 50.0f);
            ImGui::TableSetupColumn("Output / Error", ImGuiTableColumnFlags_WidthStretch, 0.64f);
            ImGui::TableHeadersRow();

            for (const auto& r : script_report_->results) {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::Text("%d", r.index);
                ImGui::TableSetColumnIndex(1);
                ImGui::TextUnformatted(r.name.c_str());
                ImGui::TableSetColumnIndex(2);
                ImGui::TextColored(color_for_script_status(r.status), "%s", atcore::to_string(r.status));
                ImGui::TableSetColumnIndex(3);
                ImGui::Text("%lld", static_cast<long long>(r.duration_ms));
                ImGui::TableSetColumnIndex(4);
                if (!r.error_message.empty()) {
                    ImGui::TextColored(kDangerRed, "%s", r.error_message.c_str());
                } else if (!r.printed_lines.empty()) {
                    ImGui::TextUnformatted(r.printed_lines.back().c_str());
                } else if (!r.last_matched_line.empty()) {
                    ImGui::TextUnformatted(r.last_matched_line.c_str());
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
    ImGui::TextWrapped("Cellular modem AT command and automated testing tool for Windows and Linux.");
    ImGui::Spacing();
    ImGui::BulletText("Script-driven module test suites (Universal 3GPP, SIMCOM A76XX, SIM7600, Quectel EC200U/EC20, LYNQ L511C/L501)");
    ImGui::BulletText("Preferred AT command catalog & compact saved command slots");
    ImGui::BulletText("SMS & Voice Call testing");
    ImGui::BulletText("MQTT / TCP-MQTT / MQTTS with TLS certificate upload");
    ImGui::BulletText("Headless script runner for automated testing & reports");
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::TextColored(kAccentBlue, "linhkienthuduc.com  |  tdlogy.com");
}

void MainApp::render_console() {
    if (font_tab_bold_) ImGui::PushFont(font_tab_bold_);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Serial Console");
    if (font_tab_bold_) ImGui::PopFont();

    ImGui::SameLine(0.0f, 12.0f);
    if (ImGui::Button("Clear")) {
        log_sink_.clear();
    }
    ImGui::SameLine();
    if (ImGui::Button("Copy All")) {
        const std::string text = log_sink_.copy_all(console_timestamps_);
        SDL_SetClipboardText(text.c_str());
    }
    ImGui::SameLine();
    ImGui::Checkbox("Auto-scroll", &console_auto_scroll_);
    ImGui::SameLine();
    ImGui::Checkbox("Timestamps", &console_timestamps_);

    ImGui::Spacing();

    ImGui::PushStyleColor(ImGuiCol_ChildBg, kConsoleBg);
    ImGui::BeginChild("ConsoleScroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders,
                      ImGuiWindowFlags_HorizontalScrollbar);

    if (font_mono_) ImGui::PushFont(font_mono_);
    const uint64_t prev_version = cached_console_version_;
    log_sink_.snapshot_if_changed(cached_console_version_, cached_console_lines_);
    const bool has_new_lines = (cached_console_version_ != prev_version);

    ImGuiListClipper clipper;
    clipper.Begin(static_cast<int>(cached_console_lines_.size()));
    while (clipper.Step()) {
        for (int idx = clipper.DisplayStart; idx < clipper.DisplayEnd; ++idx) {
            const auto& line = cached_console_lines_[idx];
            if (console_timestamps_) {
                ImGui::TextDisabled("[%s] ", line.timestamp.c_str());
                ImGui::SameLine(0.0f, 0.0f);
            }
            ImGui::PushStyleColor(ImGuiCol_Text, color_for_level(line.level));
            ImGui::TextUnformatted(line.text.c_str());
            ImGui::PopStyleColor();
        }
    }

    if (console_auto_scroll_ && has_new_lines && ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - s(40.0f)) {
        ImGui::SetScrollHereY(1.0f);
    }
    if (font_mono_) ImGui::PopFont();

    ImGui::EndChild();
    ImGui::PopStyleColor();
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
