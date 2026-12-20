#pragma once

#include "atcore/AtEngine.hpp"
#include "atcore/ScriptRunner.hpp"
#include "atcore/Workflows.hpp"
#include "atcore/XmlConfig.hpp"
#include "atplatform/Platform.hpp"

#include <memory>
#include <mutex>
#include <string>
#include <vector>

struct ImFont;

namespace atui {

struct ConsoleLine {
    atcore::LogLevel level;
    std::string text;
    std::string timestamp;
};

struct ScriptPreset {
    std::string label;
    std::string path;
};

class GuiLogSink : public atcore::ILogSink {
public:
    explicit GuiLogSink(atcore::IClock& clock);

    void log(atcore::LogLevel level, std::string_view message) override;
    void clear();
    std::string copy_all(bool with_timestamps) const;
    uint64_t version() const;
    void snapshot_if_changed(uint64_t& seen_version, uint64_t& seen_trim_offset, std::vector<ConsoleLine>& out) const;

private:
    atcore::IClock& clock_;
    mutable std::mutex mutex_;
    std::vector<ConsoleLine> lines_;
    uint64_t version_ = 0;
    uint64_t trim_offset_ = 0;
};

class MainApp {
public:
    MainApp();
    ~MainApp();

    void set_executable_dir(std::string dir);
    void load_fonts(float ui_scale, float fb_scale);
    void apply_theme(float ui_scale);
    void tick();
    void render();

private:
    float s(float px) const;
    void refresh_ports();
    void refresh_scripts();
    void load_script_from_path(const std::string& path);
    void connect_selected();
    void disconnect();
    void save_config();
    std::string generate_random_id() const;

    void render_connection_bar();
    void render_tabs();
    void render_tab_scripts_info();
    void render_tab_quick_at();
    void render_tab_commands();
    void render_tab_sms_call();
    void render_tab_mqtt();
    void render_tab_about();
    void render_console();
    void render_telemetry_bar();
    void render_status_bar();

    void handle_auto_reconnect();
    void handle_script_loop();
    void send_console_input();
    std::string build_timestamp_slug() const;

    atplatform::SteadyClock clock_;
    atplatform::StdFileSystem fs_;
    GuiLogSink log_sink_;
    std::unique_ptr<atcore::ISerialTransport> serial_;
    atcore::AtEngine engine_;
    std::string exe_dir_;
    std::string config_path_ = "config.xml";
    atcore::AppConfig config_;

    // Fonts
    ImFont* font_ui_ = nullptr;
    ImFont* font_tab_bold_ = nullptr;
    ImFont* font_title_bold_ = nullptr;
    ImFont* font_mono_ = nullptr;

    // Layout & DPI state
    float ui_scale_ = 1.0f;
    float left_panel_ratio_ = 0.50f;

    // Serial connection UI state
    std::vector<atplatform::SerialPortInfo> ports_;
    int selected_port_idx_ = -1;
    int selected_baud_idx_ = 2;  // 115200
    bool dtr_enabled_ = true;
    bool rts_enabled_ = true;
    bool auto_reconnect_ = false;
    bool want_connected_ = false;
    std::string last_connected_port_;
    int last_connected_baud_ = 115200;
    int64_t last_reconnect_check_ms_ = 0;

    // Scripts & Info tab
    std::vector<ScriptPreset> script_presets_;
    int selected_script_idx_ = -1;
    std::string script_path_;
    std::string report_export_path_ = "script_report.txt";
    std::string script_text_;
    std::string script_parse_error_;
    std::shared_ptr<atcore::ScriptReport> script_report_;
    int script_loop_count_ = 1;
    int script_loop_total_ = 1;
    int script_loop_current_ = 0;
    int script_loop_passed_ = 0;
    int script_loop_failed_ = 0;
    bool script_loop_active_ = false;
    std::string script_loop_source_;
    std::string script_loop_base_dir_;

    // Commands tab
    int selected_catalog_idx_ = 0;
    std::string custom_cmd_ = "AT";

    // SMS / Call tab
    std::string sms_phone_;
    std::string sms_message_;
    std::string call_phone_;

    // MQTT tab (TCP / AT / MQTTS)
    int mqtt_mode_idx_ = 0;  // 0: MQTT, 1: TCP-MQTT, 2: MQTTS
    std::string mqtt_broker_ = "test.mosquitto.org";
    int mqtt_port_ = 1883;
    std::string mqtt_client_id_;
    int mqtt_keep_alive_ = 60;
    bool mqtt_clean_session_ = true;
    std::string mqtt_user_;
    std::string mqtt_pass_;
    bool mqtt_will_flag_ = false;
    std::string mqtt_will_topic_;
    std::string mqtt_will_msg_;
    bool mqtt_will_retained_ = false;
    bool mqtt_use_ca_ = false;
    bool mqtt_use_cert_ = false;
    bool mqtt_use_key_ = false;
    std::string mqtt_ca_file_ = "./cert/mosquitto.org.crt";
    std::string mqtt_cert_file_;
    std::string mqtt_key_file_;
    std::string mqtt_sub_topic_;
    std::string mqtt_pub_topic_;
    std::string mqtt_pub_msg_ = "linhkienthuduc.com";
    int mqtt_pub_qos_idx_ = 1;
    bool mqtt_pub_retained_ = false;
    std::shared_ptr<atcore::MqttSessionHandle> mqtt_handle_;

    // Console options & cached view
    struct ConsolePos {
        int line = -1;
        size_t col = 0;
    };

    bool has_console_selection() const;
    void clear_console_selection();
    std::string format_visible_line(int visible_idx) const;
    std::string get_console_selected_text() const;
    void rebuild_filtered_console();

    bool console_auto_scroll_ = true;
    bool console_timestamps_ = false;
    bool console_hex_view_ = false;
    bool console_show_tx_ = true;
    bool console_show_rx_ = true;
    bool console_show_err_ = true;
    bool console_show_sys_ = true;
    std::string console_filter_;
    uint64_t cached_console_version_ = 0;
    uint64_t cached_console_trim_offset_ = 0;
    std::vector<ConsoleLine> cached_console_lines_;
    std::vector<int> filtered_console_indices_;
    bool console_selecting_ = false;
    ConsolePos console_sel_anchor_{};
    ConsolePos console_sel_cursor_{};

    // Quick send bar under console
    std::string console_input_;
    int console_line_ending_idx_ = 0;  // 0: CRLF, 1: CR, 2: LF, 3: None
    bool console_send_hex_ = false;
    std::vector<std::string> console_history_;
    int console_history_pos_ = -1;
    std::string console_history_draft_;
};

}  // namespace atui
