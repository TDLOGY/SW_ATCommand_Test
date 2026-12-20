#include "atcore/ScriptRunner.hpp"
#include "atcore/Parsers.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>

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

std::string to_upper(std::string_view sv) {
    std::string out(sv);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::toupper(c));
    });
    return out;
}

std::string unescape_command(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            char next = s[i + 1];
            if (next == 'r') { out.push_back('\r'); ++i; continue; }
            if (next == 'n') { out.push_back('\n'); ++i; continue; }
            if (next == '\\') { out.push_back('\\'); ++i; continue; }
            if ((next == 'x' || next == 'X') && i + 3 < s.size()) {
                std::string hex(s.substr(i + 2, 2));
                char* endp = nullptr;
                unsigned long val = std::strtoul(hex.c_str(), &endp, 16);
                if (endp == hex.c_str() + 2) {
                    out.push_back(static_cast<char>(val));
                    i += 3;
                    continue;
                }
            }
        }
        out.push_back(s[i]);
    }
    return out;
}

std::string interpolate_template(
    const std::string& tmpl,
    const StepResult& res,
    const std::string& last_line) {
    std::string out;
    out.reserve(tmpl.size() + 32);
    for (size_t i = 0; i < tmpl.size(); ++i) {
        if (tmpl[i] == '$' && i + 1 < tmpl.size()) {
            if (tmpl[i + 1] >= '0' && tmpl[i + 1] <= '9') {
                size_t idx = static_cast<size_t>(tmpl[i + 1] - '0');
                if (idx < res.captured_groups.size()) {
                    out += res.captured_groups[idx];
                }
                ++i;
                continue;
            }
            if (tmpl.compare(i, 5, "$LAST") == 0) {
                out += last_line;
                i += 4;
                continue;
            }
            if (tmpl.compare(i, 5, "$STEP") == 0) {
                out += res.name;
                i += 4;
                continue;
            }
            if (tmpl.compare(i, 7, "$STATUS") == 0) {
                out += to_string(res.status);
                i += 6;
                continue;
            }
        }
        out.push_back(tmpl[i]);
    }
    return out;
}

std::string csv_escape(std::string_view s) {
    bool needs_quote = s.find_first_of(",\"\r\n") != std::string_view::npos;
    if (!needs_quote) return std::string(s);
    std::string out = "\"";
    for (char c : s) {
        if (c == '"') out += "\"\"";
        else out.push_back(c);
    }
    out += "\"";
    return out;
}

bool parse_int64(const std::string& s, int64_t& out) {
    if (s.empty()) return false;
    char* endp = nullptr;
    long long v = std::strtoll(s.c_str(), &endp, 10);
    if (endp == s.c_str() || (endp && *endp != '\0') || v < 0) return false;
    out = static_cast<int64_t>(v);
    return true;
}

class TestScriptWorkflow : public StepListWorkflow {
public:
    TestScriptWorkflow(TestScript script, std::shared_ptr<ScriptReport> report, bool log_step_results = true)
        : StepListWorkflow("Test Script", {}),
          script_(std::move(script)),
          report_(std::move(report)),
          log_step_results_(log_step_results) {
        if (!report_) {
            report_ = std::make_shared<ScriptReport>();
        }
        report_->results.clear();
        report_->passed = 0;
        report_->failed = 0;
        report_->skipped = 0;
        report_->total_duration_ms = 0;

        for (size_t i = 0; i < script_.steps.size(); ++i) {
            StepResult sr;
            sr.index = static_cast<int>(i + 1);
            sr.name = script_.steps[i].name.empty()
                          ? (script_.steps[i].is_delay_only ? "Delay" : script_.steps[i].send_cmd)
                          : script_.steps[i].name;
            sr.command = script_.steps[i].is_delay_only
                             ? ("DELAY " + std::to_string(script_.steps[i].delay_ms) + "ms")
                             : script_.steps[i].send_cmd;
            report_->results.push_back(std::move(sr));
        }

        build_steps();
    }

    void on_finish(EngineStatus /*status*/, const std::string& /*message*/, WorkflowContext& ctx) override {
        if (finished_) return;
        finished_ = true;

        int64_t total = 0;
        int passed = 0;
        int failed = 0;
        int skipped = 0;
        for (auto& r : report_->results) {
            total += r.duration_ms;
            if (r.status == StepResultStatus::Pass) ++passed;
            else if (r.status == StepResultStatus::Fail || r.status == StepResultStatus::Timeout) ++failed;
            else if (r.status == StepResultStatus::Pending ||
                     r.status == StepResultStatus::Running ||
                     r.status == StepResultStatus::Skipped) {
                r.status = StepResultStatus::Skipped;
                ++skipped;
            }
        }
        report_->passed = passed;
        report_->failed = failed;
        report_->skipped = skipped;
        report_->total_duration_ms = total;

        if (ctx.log) {
            if (log_step_results_) {
                ctx.log->log(LogLevel::Highlight, "\n" + report_->format_text());
            } else {
                std::ostringstream oss;
                oss << "[SCRIPT] Finished: " << report_->passed << " passed, "
                    << report_->failed << " failed, " << report_->skipped << " skipped ("
                    << report_->total_duration_ms << " ms)\n";
                ctx.log->log(LogLevel::System, oss.str());
            }
        }
    }

private:
    struct RuntimeStepState {
        int64_t start_ms = 0;
        bool started = false;
        int retries_used = 0;
        std::vector<bool> matched_sub;
        std::vector<bool> matched_re;
        std::string last_line;
    };

    void finalize_step_prints(size_t idx, WorkflowContext& ctx) {
        auto& res = report_->results[idx];
        const auto& def = script_.steps[idx];
        const std::string& last = runtime_[idx].last_line;
        res.last_matched_line = last;
        for (const auto& tmpl : def.print_templates) {
            std::string rendered = interpolate_template(tmpl, res, last);
            res.printed_lines.push_back(rendered);
            if (log_step_results_ && ctx.log) {
                ctx.log->log(LogLevel::Highlight, "[SCRIPT] " + rendered + "\n");
            }
        }
    }

    StepTransition advance_after(size_t idx, StepResultStatus status, const std::string& err, WorkflowContext& ctx) {
        auto& res = report_->results[idx];
        res.status = status;
        res.error_message = err;
        if (ctx.clock) {
            res.duration_ms = std::max<int64_t>(0, ctx.clock->now_ms() - runtime_[idx].start_ms);
        }

        if (status == StepResultStatus::Pass) {
            finalize_step_prints(idx, ctx);
            if (idx + 1 >= script_.steps.size()) {
                return StepTransition::complete("Script finished");
            }
            return StepTransition::jump("script_" + std::to_string(idx + 1));
        }

        const auto& def = script_.steps[idx];
        if (log_step_results_ && ctx.log) {
            ctx.log->log(
                LogLevel::Error,
                "[SCRIPT " + std::string(to_string(status)) + "] " + res.name + ": " + err + "\n");
        }
        if (def.on_fail == OnFailPolicy::Continue && (idx + 1) < script_.steps.size()) {
            return StepTransition::jump("script_" + std::to_string(idx + 1));
        }
        return StepTransition::fail(res.name + " " + std::string(to_string(status)) + ": " + err);
    }

    void build_steps() {
        runtime_.resize(script_.steps.size());
        std::vector<AtStep> steps;
        steps.reserve(script_.steps.size());

        for (size_t i = 0; i < script_.steps.size(); ++i) {
            const auto& def = script_.steps[i];
            const std::string step_id = "script_" + std::to_string(i);

            if (def.is_delay_only) {
                steps.push_back(AtStep{
                    .id = step_id,
                    .build_tx = nullptr,
                    .timeout_ms = def.delay_ms + 100,
                    .expect_prompt = false,
                    .is_delay_only = true,
                    .delay_ms = def.delay_ms,
                    .on_enter = [this, i](WorkflowContext& ctx) {
                        runtime_[i].start_ms = ctx.clock ? ctx.clock->now_ms() : 0;
                        auto& res = report_->results[i];
                        res.status = StepResultStatus::Pass;
                        res.duration_ms = script_.steps[i].delay_ms;
                        finalize_step_prints(i, ctx);
                    },
                    .on_rx = nullptr,
                    .on_timeout = nullptr,
                });
                continue;
            }

            std::vector<std::regex> compiled_regexes;
            for (const auto& pattern : def.expect_regexes) {
                compiled_regexes.emplace_back(pattern);
            }

            steps.push_back(AtStep{
                .id = step_id,
                .build_tx = [cmd = def.send_cmd](const WorkflowContext&) {
                    std::string payload = unescape_command(cmd);
                    if (payload.find('\r') == std::string::npos &&
                        payload.find('\n') == std::string::npos &&
                        payload.find('\x1A') == std::string::npos) {
                        payload += "\r\n";
                    }
                    return TxPayload::from_text(std::move(payload));
                },
                .timeout_ms = def.timeout_ms,
                .expect_prompt = (std::find(def.expect_substrings.begin(), def.expect_substrings.end(), ">") !=
                                  def.expect_substrings.end()),
                .is_delay_only = false,
                .delay_ms = 0,
                .on_enter = [this, i](WorkflowContext& ctx) {
                    if (!runtime_[i].started) {
                        runtime_[i].start_ms = ctx.clock ? ctx.clock->now_ms() : 0;
                        runtime_[i].started = true;
                    }
                    runtime_[i].matched_sub.assign(script_.steps[i].expect_substrings.size(), false);
                    runtime_[i].matched_re.assign(script_.steps[i].expect_regexes.size(), false);
                    runtime_[i].last_line.clear();
                    report_->results[i].status = StepResultStatus::Running;
                },
                .on_rx = [this, i, compiled_regexes = std::move(compiled_regexes)](
                             const RxEvent& ev, WorkflowContext& ctx) {
                    const auto& def_local = script_.steps[i];
                    auto& rt = runtime_[i];
                    auto& res = report_->results[i];

                    // Passively populate device metadata so running any module script updates status bar.
                    parse_ati_line(ev.text, ctx.device);
                    if (auto mfr = parse_cgmi(ev.text); mfr.has_value()) {
                        ctx.device.manufacturer_name = std::move(*mfr);
                    }
                    if (auto mdl = parse_cgmm(ev.text); mdl.has_value()) {
                        ctx.device.model = std::move(*mdl);
                    }

                    for (const auto& fail_tok : def_local.expect_fail_substrings) {
                        if (ev.text.find(fail_tok) != std::string::npos) {
                            rt.last_line = ev.text;
                            return advance_after(
                                i, StepResultStatus::Fail, "Matched fail token: " + fail_tok, ctx);
                        }
                    }

                    bool matched_any = false;
                    for (size_t s = 0; s < def_local.expect_substrings.size(); ++s) {
                        if (!rt.matched_sub[s] &&
                            ev.text.find(def_local.expect_substrings[s]) != std::string::npos) {
                            rt.matched_sub[s] = true;
                            matched_any = true;
                        }
                    }

                    for (size_t r = 0; r < compiled_regexes.size(); ++r) {
                        if (!rt.matched_re[r]) {
                            std::smatch m;
                            if (std::regex_search(ev.text, m, compiled_regexes[r])) {
                                rt.matched_re[r] = true;
                                matched_any = true;
                                res.captured_groups.clear();
                                for (size_t g = 0; g < m.size(); ++g) {
                                    res.captured_groups.push_back(m[g].str());
                                }
                            }
                        }
                    }

                    if (matched_any) {
                        // Preserve meaningful data lines over a trailing bare "OK".
                        if (ev.text != "OK" || rt.last_line.empty()) {
                            rt.last_line = ev.text;
                        }
                    } else if (!ev.text.empty() && ev.text != "OK" && ev.text != "ERROR") {
                        rt.last_line = ev.text;
                    }

                    const bool all_sub = std::all_of(rt.matched_sub.begin(), rt.matched_sub.end(),
                                                     [](bool v) { return v; });
                    const bool all_re = std::all_of(rt.matched_re.begin(), rt.matched_re.end(),
                                                    [](bool v) { return v; });
                    if (all_sub && all_re &&
                        (!def_local.expect_substrings.empty() || !def_local.expect_regexes.empty())) {
                        return advance_after(i, StepResultStatus::Pass, {}, ctx);
                    }
                    return StepTransition::stay();
                },
                .on_timeout = [this, i, step_id](WorkflowContext& ctx) {
                    const auto& def_local = script_.steps[i];
                    if (runtime_[i].retries_used < def_local.retries) {
                        ++runtime_[i].retries_used;
                        if (ctx.log) {
                            ctx.log->log(
                                LogLevel::System,
                                "[SCRIPT RETRY " + std::to_string(runtime_[i].retries_used) + "/" +
                                    std::to_string(def_local.retries) + "] " + report_->results[i].name + "\n");
                        }
                        if (def_local.retry_delay_ms > 0) {
                            return StepTransition::retry_after(def_local.retry_delay_ms, step_id);
                        }
                        return StepTransition::jump(step_id);
                    }
                    return advance_after(
                        i, StepResultStatus::Timeout,
                        "Timed out after " + std::to_string(def_local.timeout_ms) + " ms" +
                            (def_local.retries > 0
                                 ? (" (" + std::to_string(def_local.retries + 1) + " attempts)")
                                 : ""),
                        ctx);
                },
            });
        }

        set_steps(std::move(steps));
    }

    TestScript script_;
    std::shared_ptr<ScriptReport> report_;
    std::vector<RuntimeStepState> runtime_;
    bool log_step_results_ = true;
    bool finished_ = false;
};

}  // namespace

std::string ScriptReport::format_text() const {
    std::ostringstream oss;
    oss << "=== AT Test Script Report ===\n";
    for (const auto& r : results) {
        oss << "[" << r.index << "] " << to_string(r.status) << " | " << r.name
            << " | Input: " << r.command;
        if (!r.printed_lines.empty()) {
            oss << " | Output: ";
            for (size_t i = 0; i < r.printed_lines.size(); ++i) {
                if (i > 0) oss << " | ";
                oss << r.printed_lines[i];
            }
        } else if (!r.last_matched_line.empty() && r.error_message.empty()) {
            oss << " | Output: " << r.last_matched_line;
        }
        if (!r.error_message.empty()) {
            oss << " | Error: " << r.error_message;
        }
        oss << " (" << r.duration_ms << " ms)\n";
    }
    oss << "Summary: " << passed << " passed, " << failed << " failed, "
        << skipped << " skipped, total " << total_duration_ms << " ms\n";
    return oss.str();
}

std::string ScriptReport::format_csv() const {
    std::ostringstream oss;
    oss << "Index,Step,Command,Status,DurationMs,Output,Error\n";
    for (const auto& r : results) {
        std::string joined;
        if (!r.printed_lines.empty()) {
            for (size_t i = 0; i < r.printed_lines.size(); ++i) {
                if (i > 0) joined += " | ";
                joined += r.printed_lines[i];
            }
        } else if (!r.last_matched_line.empty() && r.error_message.empty()) {
            joined = r.last_matched_line;
        }
        oss << r.index << ","
            << csv_escape(r.name) << ","
            << csv_escape(r.command) << ","
            << to_string(r.status) << ","
            << r.duration_ms << ","
            << csv_escape(joined) << ","
            << csv_escape(r.error_message) << "\n";
    }
    return oss.str();
}

bool parse_bool(const std::string& s, bool& out) {
    const std::string u = to_upper(s);
    if (u == "TRUE" || u == "YES" || u == "1" || u == "ON") { out = true; return true; }
    if (u == "FALSE" || u == "NO" || u == "0" || u == "OFF") { out = false; return true; }
    return false;
}

std::string strip_yaml_comment(std::string_view line) {
    bool in_single = false;
    bool in_double = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '\'' && !in_double) {
            if (in_single && i + 1 < line.size() && line[i + 1] == '\'') {
                ++i;
            } else {
                in_single = !in_single;
            }
        } else if (c == '"' && !in_single) {
            if (i == 0 || line[i - 1] != '\\') {
                in_double = !in_double;
            }
        } else if (c == '#' && !in_single && !in_double) {
            if (i == 0 || std::isspace(static_cast<unsigned char>(line[i - 1]))) {
                return std::string(line.substr(0, i));
            }
        }
    }
    return std::string(line);
}

std::string unquote_yaml_scalar(std::string_view raw) {
    std::string s = trim(raw);
    if (s.size() >= 2 && s.front() == '\'' && s.back() == '\'') {
        std::string out;
        out.reserve(s.size() - 2);
        for (size_t i = 1; i + 1 < s.size(); ++i) {
            if (s[i] == '\'' && i + 2 < s.size() && s[i + 1] == '\'') {
                out.push_back('\'');
                ++i;
            } else {
                out.push_back(s[i]);
            }
        }
        return out;
    }
    if (s.size() >= 2 && s.front() == '"' && s.back() == '"') {
        std::string out;
        out.reserve(s.size() - 2);
        for (size_t i = 1; i + 1 < s.size(); ++i) {
            if (s[i] == '\\' && i + 2 < s.size()) {
                char n = s[i + 1];
                if (n == '"')       { out.push_back('"');  ++i; continue; }
                if (n == '\\')      { out.push_back('\\'); ++i; continue; }
                if (n == 'n')       { out.push_back('\n'); ++i; continue; }
                if (n == 'r')       { out.push_back('\r'); ++i; continue; }
                if (n == 't')       { out.push_back('\t'); ++i; continue; }
                // Preserve \xHH sequences so unescape_command() can emit binary bytes.
                out.push_back(s[i]);
            } else {
                out.push_back(s[i]);
            }
        }
        return out;
    }
    return s;
}

std::vector<std::string> parse_yaml_scalar_or_flow_list(std::string_view raw) {
    std::string s = trim(raw);
    std::vector<std::string> items;
    if (s.empty()) return items;

    if (s.size() >= 2 && s.front() == '[' && s.back() == ']') {
        std::string inner = s.substr(1, s.size() - 2);
        bool in_single = false;
        bool in_double = false;
        size_t start = 0;
        for (size_t i = 0; i < inner.size(); ++i) {
            char c = inner[i];
            if (c == '\'' && !in_double) {
                if (in_single && i + 1 < inner.size() && inner[i + 1] == '\'') ++i;
                else in_single = !in_single;
            } else if (c == '"' && !in_single) {
                if (i == 0 || inner[i - 1] != '\\') in_double = !in_double;
            } else if (c == ',' && !in_single && !in_double) {
                std::string tok = unquote_yaml_scalar(inner.substr(start, i - start));
                if (!tok.empty()) items.push_back(std::move(tok));
                start = i + 1;
            }
        }
        std::string tail = unquote_yaml_scalar(inner.substr(start));
        if (!tail.empty()) items.push_back(std::move(tail));
        return items;
    }

    items.push_back(unquote_yaml_scalar(s));
    return items;
}

bool is_yaml_script(std::string_view text) {
    std::istringstream iss{std::string(text)};
    std::string raw_line;
    while (std::getline(iss, raw_line)) {
        if (!raw_line.empty() && raw_line.back() == '\r') raw_line.pop_back();
        std::string cleaned = strip_yaml_comment(raw_line);
        std::string trimmed = trim(cleaned);
        if (trimmed.empty()) continue;
        // Must be at top level (indent 0) to detect YAML document header.
        if (cleaned[0] != ' ' && cleaned[0] != '\t') {
            if (trimmed.rfind("steps:", 0) == 0 ||
                trimmed.rfind("defaults:", 0) == 0 ||
                trimmed.rfind("name:", 0) == 0) {
                return true;
            }
        }
    }
    return false;
}

ScriptParseResult parse_yaml_script(std::string_view text, std::string_view base_dir, int depth) {
    ScriptParseResult out;
    if (depth > 4) {
        out.ok = false;
        out.error = "Maximum YAML include depth exceeded (circular include?)";
        out.error_line = 1;
        return out;
    }

    std::istringstream iss{std::string(text)};
    std::string raw_line;
    int line_no = 0;

    enum class Section { None, Defaults, Include, Steps };
    Section section = Section::None;

    std::vector<ScriptStep> own_steps;
    std::vector<std::string> pending_includes;
    std::vector<int> pending_include_lines;

    int64_t default_timeout_ms = 2000;
    OnFailPolicy default_on_fail = OnFailPolicy::Stop;
    bool default_expect_ok = true;

    bool in_step = false;
    ScriptStep current;
    bool current_expect_ok = true;
    int step_indent = -1;
    std::string active_list_key;
    int list_key_indent = -1;

    auto validate_regex = [&](const std::string& pattern, int ln) -> bool {
        try {
            std::regex re(pattern);
            (void)re;
            return true;
        } catch (const std::regex_error& e) {
            out.ok = false;
            out.error = std::string("Invalid regex: ") + e.what();
            out.error_line = ln;
            return false;
        }
    };

    auto flush_step = [&]() -> bool {
        if (!in_step) return true;
        if (!current.is_delay_only && current.send_cmd.empty()) {
            out.ok = false;
            out.error = "YAML step is missing 'send' or 'delay'";
            out.error_line = current.source_line;
            return false;
        }
        if (!current.is_delay_only && current_expect_ok) {
            if (std::find(current.expect_substrings.begin(), current.expect_substrings.end(), "OK") ==
                current.expect_substrings.end()) {
                current.expect_substrings.push_back("OK");
            }
        }
        if (!current.is_delay_only &&
            current.expect_substrings.empty() &&
            current.expect_regexes.empty()) {
            out.ok = false;
            out.error = "YAML step with expect_ok: false must specify 'expect' or 'regex'";
            out.error_line = current.source_line;
            return false;
        }
        out.script.steps.push_back(std::move(current));
        current = ScriptStep{};
        current_expect_ok = default_expect_ok;
        in_step = false;
        active_list_key.clear();
        list_key_indent = -1;
        return true;
    };

    auto resolve_includes = [&]() -> bool {
        if (pending_includes.empty()) return true;
        std::vector<ScriptStep> base_steps;
        for (size_t i = 0; i < pending_includes.size(); ++i) {
            std::filesystem::path inc_path(pending_includes[i]);
            if (inc_path.is_relative() && !base_dir.empty()) {
                inc_path = std::filesystem::path(base_dir) / inc_path;
            }
            std::ifstream ifs(inc_path, std::ios::in | std::ios::binary);
            if (!ifs.is_open()) {
                out.ok = false;
                out.error = "Included script not found: " + inc_path.string();
                out.error_line = pending_include_lines[i];
                return false;
            }
            std::ostringstream inc_oss;
            inc_oss << ifs.rdbuf();
            auto inc_res = parse_yaml_script(inc_oss.str(), inc_path.parent_path().string(), depth + 1);
            if (!inc_res.ok) {
                out.ok = false;
                out.error = "In '" + inc_path.filename().string() + "' line " +
                            std::to_string(inc_res.error_line) + ": " + inc_res.error;
                out.error_line = pending_include_lines[i];
                return false;
            }
            for (auto& s : inc_res.script.steps) {
                base_steps.push_back(std::move(s));
            }
        }
        own_steps = std::move(out.script.steps);
        out.script.steps = std::move(base_steps);
        for (auto& s : own_steps) {
            out.script.steps.push_back(std::move(s));
        }
        return true;
    };

    auto apply_list_value = [&](const std::string& key, const std::vector<std::string>& vals, int ln) -> bool {
        if (key == "expect") {
            for (const auto& v : vals) current.expect_substrings.push_back(v);
            return true;
        }
        if (key == "regex") {
            for (const auto& v : vals) {
                if (!validate_regex(v, ln)) return false;
                current.expect_regexes.push_back(v);
            }
            return true;
        }
        if (key == "fail") {
            for (const auto& v : vals) current.expect_fail_substrings.push_back(v);
            return true;
        }
        if (key == "print") {
            for (const auto& v : vals) current.print_templates.push_back(v);
            return true;
        }
        return false;
    };

    auto apply_step_kv = [&](const std::string& key_raw, const std::string& val_raw, int key_indent, int ln) -> bool {
        std::string key = to_upper(trim(key_raw));
        std::string lower_key = key;
        std::transform(lower_key.begin(), lower_key.end(), lower_key.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        std::string val = trim(val_raw);

        active_list_key.clear();
        list_key_indent = -1;

        if (lower_key == "name") {
            current.name = unquote_yaml_scalar(val);
            return true;
        }
        if (lower_key == "send") {
            current.send_cmd = unquote_yaml_scalar(val);
            return true;
        }
        if (lower_key == "delay") {
            int64_t ms = 0;
            if (!parse_int64(unquote_yaml_scalar(val), ms)) {
                out.ok = false;
                out.error = "Invalid delay milliseconds: " + val;
                out.error_line = ln;
                return false;
            }
            current.is_delay_only = true;
            current.delay_ms = ms;
            return true;
        }
        if (lower_key == "timeout") {
            int64_t ms = 0;
            if (!parse_int64(unquote_yaml_scalar(val), ms)) {
                out.ok = false;
                out.error = "Invalid timeout milliseconds: " + val;
                out.error_line = ln;
                return false;
            }
            current.timeout_ms = ms;
            return true;
        }
        if (lower_key == "retry" || lower_key == "retries") {
            int64_t r = 0;
            if (!parse_int64(unquote_yaml_scalar(val), r) || r > 100) {
                out.ok = false;
                out.error = "Invalid retry count (0..100): " + val;
                out.error_line = ln;
                return false;
            }
            current.retries = static_cast<int>(r);
            return true;
        }
        if (lower_key == "retry_delay") {
            int64_t ms = 0;
            if (!parse_int64(unquote_yaml_scalar(val), ms)) {
                out.ok = false;
                out.error = "Invalid retry_delay milliseconds: " + val;
                out.error_line = ln;
                return false;
            }
            current.retry_delay_ms = ms;
            return true;
        }
        if (lower_key == "on_fail") {
            std::string p = to_upper(unquote_yaml_scalar(val));
            if (p == "CONTINUE") current.on_fail = OnFailPolicy::Continue;
            else if (p == "STOP") current.on_fail = OnFailPolicy::Stop;
            else {
                out.ok = false;
                out.error = "Invalid on_fail (expected stop|continue): " + val;
                out.error_line = ln;
                return false;
            }
            return true;
        }
        if (lower_key == "expect_ok") {
            bool b = true;
            if (!parse_bool(unquote_yaml_scalar(val), b)) {
                out.ok = false;
                out.error = "Invalid boolean for expect_ok: " + val;
                out.error_line = ln;
                return false;
            }
            current_expect_ok = b;
            return true;
        }
        if (lower_key == "expect" || lower_key == "regex" || lower_key == "fail" || lower_key == "print") {
            if (val.empty()) {
                active_list_key = lower_key;
                list_key_indent = key_indent;
                return true;
            }
            return apply_list_value(lower_key, parse_yaml_scalar_or_flow_list(val), ln);
        }

        out.ok = false;
        out.error = "Unknown YAML step key: " + lower_key;
        out.error_line = ln;
        return false;
    };

    while (std::getline(iss, raw_line)) {
        ++line_no;
        if (!raw_line.empty() && raw_line.back() == '\r') raw_line.pop_back();
        std::string no_comment = strip_yaml_comment(raw_line);
        std::string trimmed = trim(no_comment);
        if (trimmed.empty()) continue;

        int indent = 0;
        while (indent < static_cast<int>(no_comment.size()) &&
               (no_comment[indent] == ' ' || no_comment[indent] == '\t')) {
            ++indent;
        }

        // Top-level keys (indent 0)
        if (indent == 0 && trimmed.front() != '-') {
            auto colon = trimmed.find(':');
            if (colon == std::string::npos) {
                out.ok = false;
                out.error = "Expected 'key: value' at top level";
                out.error_line = line_no;
                return out;
            }
            if (!flush_step()) return out;
            std::string key = to_upper(trim(trimmed.substr(0, colon)));
            if (key == "NAME") {
                section = Section::None;
            } else if (key == "DEFAULTS") {
                section = Section::Defaults;
            } else if (key == "INCLUDE") {
                std::string rhs = trim(trimmed.substr(colon + 1));
                if (rhs.empty()) {
                    section = Section::Include;
                } else {
                    for (auto& inc : parse_yaml_scalar_or_flow_list(rhs)) {
                        pending_includes.push_back(std::move(inc));
                        pending_include_lines.push_back(line_no);
                    }
                    section = Section::None;
                }
            } else if (key == "STEPS") {
                section = Section::Steps;
            } else {
                out.ok = false;
                out.error = "Unknown top-level YAML key: " + trim(trimmed.substr(0, colon));
                out.error_line = line_no;
                return out;
            }
            continue;
        }

        if (section == Section::Include) {
            if (trimmed.rfind("- ", 0) == 0) {
                pending_includes.push_back(unquote_yaml_scalar(trimmed.substr(2)));
                pending_include_lines.push_back(line_no);
                continue;
            }
            out.ok = false;
            out.error = "Expected '- <file>' inside include:";
            out.error_line = line_no;
            return out;
        }

        if (section == Section::Defaults) {
            auto colon = trimmed.find(':');
            if (colon == std::string::npos) {
                out.ok = false;
                out.error = "Expected 'key: value' inside defaults";
                out.error_line = line_no;
                return out;
            }
            std::string key = to_upper(trim(trimmed.substr(0, colon)));
            std::string val = unquote_yaml_scalar(trimmed.substr(colon + 1));
            if (key == "TIMEOUT") {
                if (!parse_int64(val, default_timeout_ms)) {
                    out.ok = false;
                    out.error = "Invalid defaults.timeout: " + val;
                    out.error_line = line_no;
                    return out;
                }
            } else if (key == "ON_FAIL") {
                std::string p = to_upper(val);
                if (p == "CONTINUE") default_on_fail = OnFailPolicy::Continue;
                else if (p == "STOP") default_on_fail = OnFailPolicy::Stop;
                else {
                    out.ok = false;
                    out.error = "Invalid defaults.on_fail: " + val;
                    out.error_line = line_no;
                    return out;
                }
            } else if (key == "EXPECT_OK") {
                if (!parse_bool(val, default_expect_ok)) {
                    out.ok = false;
                    out.error = "Invalid defaults.expect_ok: " + val;
                    out.error_line = line_no;
                    return out;
                }
            } else {
                out.ok = false;
                out.error = "Unknown defaults key: " + trim(trimmed.substr(0, colon));
                out.error_line = line_no;
                return out;
            }
            continue;
        }

        if (section == Section::Steps) {
            // Check block list item inside an active step list key (expect/regex/fail/print)
            if (in_step && !active_list_key.empty() && indent > list_key_indent &&
                (trimmed == "-" || trimmed.rfind("- ", 0) == 0)) {
                std::string item = unquote_yaml_scalar(trimmed.size() > 1 ? trimmed.substr(2) : "");
                if (!apply_list_value(active_list_key, {item}, line_no)) return out;
                continue;
            }

            // New step item starting with "- " or "-" at step list indentation
            if ((trimmed == "-" || trimmed.rfind("- ", 0) == 0) &&
                (step_indent < 0 || indent <= step_indent)) {
                if (!flush_step()) return out;
                in_step = true;
                step_indent = indent;
                current = ScriptStep{};
                current.source_line = line_no;
                current.timeout_ms = default_timeout_ms;
                current.on_fail = default_on_fail;
                current_expect_ok = default_expect_ok;

                if (trimmed.size() > 2) {
                    std::string rest = trim(trimmed.substr(2));
                    auto colon = rest.find(':');
                    if (colon == std::string::npos) {
                        out.ok = false;
                        out.error = "Expected 'key: value' after '- ' in steps";
                        out.error_line = line_no;
                        return out;
                    }
                    if (!apply_step_kv(rest.substr(0, colon), rest.substr(colon + 1), indent + 2, line_no)) {
                        return out;
                    }
                }
                continue;
            }

            if (!in_step) {
                out.ok = false;
                out.error = "Expected '- ' to start a step inside 'steps:'";
                out.error_line = line_no;
                return out;
            }

            auto colon = trimmed.find(':');
            if (colon == std::string::npos) {
                out.ok = false;
                out.error = "Expected 'key: value' inside step";
                out.error_line = line_no;
                return out;
            }
            if (!apply_step_kv(trimmed.substr(0, colon), trimmed.substr(colon + 1), indent, line_no)) {
                return out;
            }
            continue;
        }
    }

    if (!flush_step()) return out;
    if (!resolve_includes()) return out;
    out.ok = true;
    return out;
}

ScriptParseResult parse_test_script(std::string_view text, std::string_view base_dir) {
    if (is_yaml_script(text)) {
        return parse_yaml_script(text, base_dir, 0);
    }

    ScriptParseResult out;
    std::istringstream iss{std::string(text)};
    std::string raw_line;
    int line_no = 0;
    bool in_step = false;
    ScriptStep current;

    auto validate_regex = [&](const std::string& pattern, int ln) -> bool {
        try {
            std::regex re(pattern);
            (void)re;
            return true;
        } catch (const std::regex_error& e) {
            out.ok = false;
            out.error = std::string("Invalid regex: ") + e.what();
            out.error_line = ln;
            return false;
        }
    };

    auto flush_step = [&]() -> bool {
        if (!in_step) return true;
        if (!current.is_delay_only && current.send_cmd.empty()) {
            out.ok = false;
            out.error = "STEP is missing SEND or DELAY directive";
            out.error_line = current.source_line;
            return false;
        }
        if (!current.is_delay_only &&
            current.expect_substrings.empty() &&
            current.expect_regexes.empty()) {
            current.expect_substrings.push_back("OK");
        }
        out.script.steps.push_back(std::move(current));
        current = ScriptStep{};
        in_step = false;
        return true;
    };

    while (std::getline(iss, raw_line)) {
        ++line_no;
        if (!raw_line.empty() && raw_line.back() == '\r') {
            raw_line.pop_back();
        }
        std::string line = trim(raw_line);
        if (line.empty() || line[0] == '#') continue;

        // 1-line shorthand: CMD => EXPECT [| timeout=...] [| fail=...] [| print=...] [| on_fail=...]
        if (auto arrow = line.find("=>"); arrow != std::string::npos) {
            if (!flush_step()) return out;

            ScriptStep st;
            st.source_line = line_no;
            st.send_cmd = trim(line.substr(0, arrow));
            st.name = st.send_cmd;
            if (st.send_cmd.empty()) {
                out.ok = false;
                out.error = "Empty command before '=>'";
                out.error_line = line_no;
                return out;
            }

            std::string rhs = trim(line.substr(arrow + 2));
            size_t pos = 0;
            bool first_part = true;
            while (true) {
                auto bar = rhs.find('|', pos);
                std::string part = trim(bar == std::string::npos ? rhs.substr(pos)
                                                                 : rhs.substr(pos, bar - pos));
                if (!part.empty()) {
                    if (first_part) {
                        if (part.rfind("regex:", 0) == 0) {
                            std::string pat = trim(part.substr(6));
                            if (!validate_regex(pat, line_no)) return out;
                            st.expect_regexes.push_back(std::move(pat));
                        } else {
                            st.expect_substrings.push_back(part);
                        }
                    } else if (auto eq = part.find('='); eq != std::string::npos) {
                        std::string key = to_upper(trim(part.substr(0, eq)));
                        std::string val = trim(part.substr(eq + 1));
                        if (key == "TIMEOUT") {
                            int64_t ms = 0;
                            if (!parse_int64(val, ms)) {
                                out.ok = false;
                                out.error = "Invalid timeout value: " + val;
                                out.error_line = line_no;
                                return out;
                            }
                            st.timeout_ms = ms;
                        } else if (key == "FAIL") {
                            st.expect_fail_substrings.push_back(val);
                        } else if (key == "PRINT") {
                            st.print_templates.push_back(val);
                        } else if (key == "EXPECT") {
                            st.expect_substrings.push_back(val);
                        } else if (key == "REGEX") {
                            if (!validate_regex(val, line_no)) return out;
                            st.expect_regexes.push_back(val);
                        } else if (key == "ON_FAIL") {
                            st.on_fail = (to_upper(val) == "CONTINUE") ? OnFailPolicy::Continue
                                                                        : OnFailPolicy::Stop;
                        } else {
                            out.ok = false;
                            out.error = "Unknown shorthand option: " + key;
                            out.error_line = line_no;
                            return out;
                        }
                    }
                }
                first_part = false;
                if (bar == std::string::npos) break;
                pos = bar + 1;
            }
            out.script.steps.push_back(std::move(st));
            continue;
        }

        // Structured multi-line directive
        auto space = line.find_first_of(" \t");
        std::string keyword = to_upper(space == std::string::npos ? line : line.substr(0, space));
        std::string arg = space == std::string::npos ? std::string{} : trim(line.substr(space + 1));

        if (keyword == "STEP") {
            if (!flush_step()) return out;
            in_step = true;
            current = ScriptStep{};
            current.name = arg.empty() ? ("Step " + std::to_string(out.script.steps.size() + 1)) : arg;
            current.source_line = line_no;
        } else if (keyword == "SEND") {
            if (!in_step) {
                in_step = true;
                current = ScriptStep{};
                current.source_line = line_no;
            }
            current.send_cmd = arg;
        } else if (keyword == "EXPECT") {
            if (!in_step) {
                out.ok = false;
                out.error = "EXPECT outside of STEP";
                out.error_line = line_no;
                return out;
            }
            current.expect_substrings.push_back(arg);
        } else if (keyword == "EXPECT_REGEX") {
            if (!in_step) {
                out.ok = false;
                out.error = "EXPECT_REGEX outside of STEP";
                out.error_line = line_no;
                return out;
            }
            if (!validate_regex(arg, line_no)) return out;
            current.expect_regexes.push_back(arg);
        } else if (keyword == "EXPECT_FAIL") {
            if (!in_step) {
                out.ok = false;
                out.error = "EXPECT_FAIL outside of STEP";
                out.error_line = line_no;
                return out;
            }
            current.expect_fail_substrings.push_back(arg);
        } else if (keyword == "TIMEOUT") {
            if (!in_step) {
                out.ok = false;
                out.error = "TIMEOUT outside of STEP";
                out.error_line = line_no;
                return out;
            }
            int64_t ms = 0;
            if (!parse_int64(arg, ms)) {
                out.ok = false;
                out.error = "Invalid TIMEOUT milliseconds: " + arg;
                out.error_line = line_no;
                return out;
            }
            current.timeout_ms = ms;
        } else if (keyword == "DELAY") {
            if (!in_step) {
                in_step = true;
                current = ScriptStep{};
                current.source_line = line_no;
            }
            int64_t ms = 0;
            if (!parse_int64(arg, ms)) {
                out.ok = false;
                out.error = "Invalid DELAY milliseconds: " + arg;
                out.error_line = line_no;
                return out;
            }
            current.is_delay_only = true;
            current.delay_ms = ms;
        } else if (keyword == "ON_FAIL") {
            if (!in_step) {
                out.ok = false;
                out.error = "ON_FAIL outside of STEP";
                out.error_line = line_no;
                return out;
            }
            std::string policy = to_upper(arg);
            if (policy == "CONTINUE") current.on_fail = OnFailPolicy::Continue;
            else if (policy == "STOP") current.on_fail = OnFailPolicy::Stop;
            else {
                out.ok = false;
                out.error = "Invalid ON_FAIL policy (expected stop|continue): " + arg;
                out.error_line = line_no;
                return out;
            }
        } else if (keyword == "PRINT") {
            if (!in_step) {
                out.ok = false;
                out.error = "PRINT outside of STEP";
                out.error_line = line_no;
                return out;
            }
            current.print_templates.push_back(arg);
        } else {
            out.ok = false;
            out.error = "Unknown directive: " + keyword;
            out.error_line = line_no;
            return out;
        }
    }

    if (!flush_step()) return out;
    out.ok = true;
    return out;
}

std::unique_ptr<IWorkflow> make_test_script_workflow(
    TestScript script,
    std::shared_ptr<ScriptReport> report_out,
    bool log_step_results) {
    return std::make_unique<TestScriptWorkflow>(
        std::move(script), std::move(report_out), log_step_results);
}

}  // namespace atcore
