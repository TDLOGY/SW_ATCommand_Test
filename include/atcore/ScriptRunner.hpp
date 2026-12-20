#pragma once

#include "atcore/AtEngine.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace atcore {

enum class OnFailPolicy {
    Stop,
    Continue
};

struct ScriptStep {
    std::string name;
    std::string send_cmd;
    bool is_delay_only = false;
    int64_t delay_ms = 0;
    std::vector<std::string> expect_substrings;
    std::vector<std::string> expect_regexes;
    std::vector<std::string> expect_fail_substrings;
    int64_t timeout_ms = 2000;
    int retries = 0;
    int64_t retry_delay_ms = 0;
    OnFailPolicy on_fail = OnFailPolicy::Stop;
    std::vector<std::string> print_templates;
    int source_line = 0;
};

struct TestScript {
    std::vector<ScriptStep> steps;
};

struct ScriptParseResult {
    bool ok = false;
    TestScript script;
    std::string error;
    int error_line = 0;
};

enum class StepResultStatus {
    Pending,
    Running,
    Pass,
    Fail,
    Timeout,
    Skipped
};

inline const char* to_string(StepResultStatus s) {
    switch (s) {
        case StepResultStatus::Pending: return "PENDING";
        case StepResultStatus::Running: return "RUNNING";
        case StepResultStatus::Pass:    return "PASS";
        case StepResultStatus::Fail:    return "FAIL";
        case StepResultStatus::Timeout: return "TIMEOUT";
        case StepResultStatus::Skipped: return "SKIPPED";
    }
    return "UNKNOWN";
}

struct StepResult {
    int index = 0;
    std::string name;
    std::string command;
    StepResultStatus status = StepResultStatus::Pending;
    int64_t duration_ms = 0;
    std::string last_matched_line;
    std::vector<std::string> captured_groups;
    std::vector<std::string> printed_lines;
    std::string error_message;
};

struct ScriptReport {
    std::vector<StepResult> results;
    int passed = 0;
    int failed = 0;
    int skipped = 0;
    int64_t total_duration_ms = 0;

    bool all_passed() const { return failed == 0 && !results.empty() && passed > 0; }
    std::string format_text() const;
    std::string format_csv() const;
};

ScriptParseResult parse_test_script(std::string_view text, std::string_view base_dir = {});

std::unique_ptr<IWorkflow> make_test_script_workflow(
    TestScript script,
    std::shared_ptr<ScriptReport> report_out,
    bool log_step_results = true);

}  // namespace atcore
