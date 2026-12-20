#include "atcore/ScriptRunner.hpp"
#include "fakes/FakeClock.hpp"
#include "fakes/InMemoryFileSystem.hpp"
#include "fakes/MockSerialTransport.hpp"
#include "fakes/RecordingLogSink.hpp"

#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <sstream>

using namespace atcore;
using namespace testfakes;

TEST(ScriptRunnerParseTest, ParsesShorthandAndMultilineSteps) {
    const std::string text = R"(
# Comment line
AT => OK | timeout=1500 | fail=ERROR | print=Alive: $LAST
AT+CGSN => regex:(\d{15}) | print=IMEI=$1

STEP Signal Check
SEND AT+CSQ
EXPECT_REGEX \+CSQ:\s*(\d+),(\d+)
EXPECT_FAIL +CSQ: 99
EXPECT OK
TIMEOUT 3000
ON_FAIL continue
PRINT RSSI=$1 BER=$2

STEP Wait
DELAY 500
)";

    auto res = parse_test_script(text);
    ASSERT_TRUE(res.ok) << res.error;
    ASSERT_EQ(res.script.steps.size(), 4u);

    EXPECT_EQ(res.script.steps[0].send_cmd, "AT");
    EXPECT_EQ(res.script.steps[0].timeout_ms, 1500);
    ASSERT_EQ(res.script.steps[0].expect_substrings.size(), 1u);
    EXPECT_EQ(res.script.steps[0].expect_substrings[0], "OK");
    ASSERT_EQ(res.script.steps[0].expect_fail_substrings.size(), 1u);
    EXPECT_EQ(res.script.steps[0].expect_fail_substrings[0], "ERROR");

    EXPECT_EQ(res.script.steps[1].send_cmd, "AT+CGSN");
    ASSERT_EQ(res.script.steps[1].expect_regexes.size(), 1u);
    EXPECT_EQ(res.script.steps[1].expect_regexes[0], R"((\d{15}))");

    EXPECT_EQ(res.script.steps[2].name, "Signal Check");
    EXPECT_EQ(res.script.steps[2].on_fail, OnFailPolicy::Continue);
    EXPECT_EQ(res.script.steps[2].timeout_ms, 3000);

    EXPECT_TRUE(res.script.steps[3].is_delay_only);
    EXPECT_EQ(res.script.steps[3].delay_ms, 500);
}

TEST(ScriptRunnerParseTest, ReportsLineNumberOnSyntaxError) {
    auto res = parse_test_script("AT => OK\nINVALID_DIRECTIVE foo\n");
    EXPECT_FALSE(res.ok);
    EXPECT_EQ(res.error_line, 2);
}

#ifdef AT_SCRIPTS_DIR
TEST(ScriptRunnerParseTest, AllBundledModuleScriptsParseCleanly) {
    const std::filesystem::path dir(AT_SCRIPTS_DIR);
    ASSERT_TRUE(std::filesystem::exists(dir));
    int count = 0;
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
        if (!entry.is_regular_file()) continue;
        const auto ext = entry.path().extension();
        if (ext != ".yaml" && ext != ".yml") continue;
        std::ifstream ifs(entry.path());
        ASSERT_TRUE(ifs.is_open()) << entry.path();
        std::ostringstream oss;
        oss << ifs.rdbuf();
        auto res = parse_test_script(oss.str(), dir.string());
        EXPECT_TRUE(res.ok) << entry.path().filename() << " line " << res.error_line << ": " << res.error;
        const std::string fname = entry.path().filename().string();
        if (fname == "01_UNIVERSAL_3GPP_INFO.yaml") {
            EXPECT_GE(res.script.steps.size(), 20u);
        } else if (fname.rfind("06_", 0) == 0 || fname.rfind("07_", 0) == 0) {
            EXPECT_GE(res.script.steps.size(), 6u) << fname;
        } else {
            // Vendor scripts inherit 01_UNIVERSAL_3GPP_INFO.yaml via include:
            EXPECT_GT(res.script.steps.size(), 23u) << fname;
        }
        ++count;
    }
    EXPECT_EQ(count, 7);
}
#endif

TEST(ScriptRunnerParseTest, MissingIncludeReportsErrorLine) {
    auto res = parse_test_script("name: Bad\ninclude: DOES_NOT_EXIST.yaml\nsteps:\n  - send: AT\n");
    EXPECT_FALSE(res.ok);
    EXPECT_EQ(res.error_line, 2);
}

TEST(ScriptRunnerParseTest, ParsesYamlDefaultsListsAndErrors) {
    const std::string yaml = R"(
name: Sample Check
defaults:
  timeout: 3000
  on_fail: continue
  expect_ok: true

steps:
  - send: AT
    print: "Alive: $LAST"

  - name: Check SIM
    send: AT+CPIN?
    expect:
      - '+CPIN: READY'
    fail: [ERROR, '+CME ERROR:']
    print: 'SIM=$LAST'

  - name: Check IMEI
    send: AT+CGSN
    regex: '(\d{15})'
    timeout: 1500
    on_fail: stop
    print: 'IMEI=$1'

  - name: Pause
    delay: 250

  - name: Prompt Only
    send: 'AT+CMGS="0988888888"'
    expect: ['>']
    expect_ok: false
)";

    auto res = parse_test_script(yaml);
    ASSERT_TRUE(res.ok) << "line " << res.error_line << ": " << res.error;
    ASSERT_EQ(res.script.steps.size(), 5u);

    EXPECT_EQ(res.script.steps[0].send_cmd, "AT");
    EXPECT_EQ(res.script.steps[0].timeout_ms, 3000);
    EXPECT_EQ(res.script.steps[0].on_fail, OnFailPolicy::Continue);
    ASSERT_EQ(res.script.steps[0].expect_substrings.size(), 1u);
    EXPECT_EQ(res.script.steps[0].expect_substrings[0], "OK");

    EXPECT_EQ(res.script.steps[1].name, "Check SIM");
    ASSERT_EQ(res.script.steps[1].expect_substrings.size(), 2u);  // '+CPIN: READY' + auto 'OK'
    ASSERT_EQ(res.script.steps[1].expect_fail_substrings.size(), 2u);

    EXPECT_EQ(res.script.steps[2].timeout_ms, 1500);
    EXPECT_EQ(res.script.steps[2].on_fail, OnFailPolicy::Stop);
    ASSERT_EQ(res.script.steps[2].expect_regexes.size(), 1u);
    EXPECT_EQ(res.script.steps[2].expect_regexes[0], R"((\d{15}))");

    EXPECT_TRUE(res.script.steps[3].is_delay_only);
    EXPECT_EQ(res.script.steps[3].delay_ms, 250);

    // expect_ok: false must NOT append "OK"
    ASSERT_EQ(res.script.steps[4].expect_substrings.size(), 1u);
    EXPECT_EQ(res.script.steps[4].expect_substrings[0], ">");

    // Syntax error line reporting
    auto bad = parse_test_script("steps:\n  - send: AT\n    unknown_key: 123\n");
    EXPECT_FALSE(bad.ok);
    EXPECT_EQ(bad.error_line, 3);
}

TEST(ScriptRunnerExecTest, ExecutesYamlScriptEndToEnd) {
    const std::string yaml = R"(
name: Modem Quick Test
defaults:
  timeout: 2000
  on_fail: continue
steps:
  - name: Signal
    send: AT+CSQ
    regex: '\+CSQ:\s*(\d+),(\d+)'
    fail: '+CSQ: 99'
    print: 'RSSI=$1 BER=$2'
  - name: Firmware
    send: AT+CGMR
    print: 'FW=$LAST'
)";
    auto parsed = parse_test_script(yaml);
    ASSERT_TRUE(parsed.ok) << parsed.error;

    MockSerialTransport serial;
    FakeClock clock;
    InMemoryFileSystem fs;
    RecordingLogSink log;
    AtEngine engine(serial, clock, fs, log);
    serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });

    auto report = std::make_shared<ScriptReport>();
    ASSERT_TRUE(engine.start(make_test_script_workflow(parsed.script, report)));

    EXPECT_EQ(serial.last_tx_text(), "AT+CSQ\r\n");
    serial.inject_rx("+CSQ: 24,0\r\nOK\r\n");
    engine.tick();

    EXPECT_EQ(serial.last_tx_text(), "AT+CGMR\r\n");
    serial.inject_rx("A7670C_V1.0\r\nOK\r\n");
    engine.tick();

    EXPECT_EQ(engine.status(), EngineStatus::Completed);
    EXPECT_TRUE(report->all_passed());
    EXPECT_TRUE(log.contains("RSSI=24 BER=0"));
    EXPECT_TRUE(log.contains("FW=A7670C_V1.0"));
}

TEST(ScriptRunnerExecTest, RunsExpectRegexPrintDelayAndGeneratesReport) {
    const std::string text = R"(
AT => OK | print=Check=$LAST
STEP Read IMEI
SEND AT+CGSN
EXPECT_REGEX (\d{15})
EXPECT OK
PRINT IMEI=$1
STEP Pause
DELAY 250
STEP Signal
SEND AT+CSQ
EXPECT_REGEX \+CSQ:\s*(\d+),(\d+)
EXPECT_FAIL +CSQ: 99
EXPECT OK
ON_FAIL continue
PRINT RSSI=$1 BER=$2
)";
    auto parsed = parse_test_script(text);
    ASSERT_TRUE(parsed.ok) << parsed.error;

    MockSerialTransport serial;
    FakeClock clock;
    InMemoryFileSystem fs;
    RecordingLogSink log;
    AtEngine engine(serial, clock, fs, log);
    serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });

    auto report = std::make_shared<ScriptReport>();
    ASSERT_TRUE(engine.start(make_test_script_workflow(parsed.script, report)));

    EXPECT_EQ(serial.last_tx_text(), "AT\r\n");
    clock.advance(25);
    serial.inject_rx("OK\r\n");
    engine.tick();

    EXPECT_EQ(serial.last_tx_text(), "AT+CGSN\r\n");
    clock.advance(40);
    serial.inject_rx("861779065998608\r\nOK\r\n");
    engine.tick();

    // Now on delay step (250ms)
    clock.advance(249);
    engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CGSN\r\n");
    clock.advance(1);
    engine.tick();

    EXPECT_EQ(serial.last_tx_text(), "AT+CSQ\r\n");
    clock.advance(30);
    serial.inject_rx("+CSQ: 25,0\r\nOK\r\n");
    engine.tick();

    EXPECT_EQ(engine.status(), EngineStatus::Completed);
    EXPECT_TRUE(report->all_passed());
    EXPECT_EQ(report->passed, 4);
    EXPECT_EQ(report->failed, 0);
    EXPECT_TRUE(log.contains("IMEI=861779065998608"));
    EXPECT_TRUE(log.contains("RSSI=25 BER=0"));

    std::string txt = report->format_text();
    EXPECT_NE(txt.find("PASS"), std::string::npos);
    EXPECT_NE(txt.find("IMEI=861779065998608"), std::string::npos);
    std::string csv = report->format_csv();
    EXPECT_NE(csv.find("Index,Step,Command,Status"), std::string::npos);
}

TEST(ScriptRunnerExecTest, HandlesContinueAndStopOnFailAndTimeout) {
    // ON_FAIL continue proceeds to next step
    {
        auto parsed = parse_test_script(R"(
STEP Failing
SEND AT+BAD
EXPECT OK
EXPECT_FAIL ERROR
ON_FAIL continue
STEP Second
SEND AT
EXPECT OK
)");
        ASSERT_TRUE(parsed.ok);
        MockSerialTransport serial;
        FakeClock clock;
        InMemoryFileSystem fs;
        RecordingLogSink log;
        AtEngine engine(serial, clock, fs, log);
        serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });
        auto report = std::make_shared<ScriptReport>();

        ASSERT_TRUE(engine.start(make_test_script_workflow(parsed.script, report)));
        serial.inject_rx("ERROR\r\n");
        engine.tick();

        EXPECT_EQ(serial.last_tx_text(), "AT\r\n");
        serial.inject_rx("OK\r\n");
        engine.tick();

        EXPECT_EQ(report->results[0].status, StepResultStatus::Fail);
        EXPECT_EQ(report->results[1].status, StepResultStatus::Pass);
        EXPECT_EQ(report->passed, 1);
        EXPECT_EQ(report->failed, 1);
    }

    // ON_FAIL stop aborts and marks remaining steps skipped
    {
        auto parsed = parse_test_script(R"(
STEP WillTimeout
SEND AT+HANG
EXPECT OK
TIMEOUT 500
ON_FAIL stop
STEP NeverRuns
SEND AT
EXPECT OK
)");
        ASSERT_TRUE(parsed.ok);
        MockSerialTransport serial;
        FakeClock clock;
        InMemoryFileSystem fs;
        RecordingLogSink log;
        AtEngine engine(serial, clock, fs, log);
        auto report = std::make_shared<ScriptReport>();

        ASSERT_TRUE(engine.start(make_test_script_workflow(parsed.script, report)));
        clock.advance(501);
        engine.tick();

        EXPECT_EQ(engine.status(), EngineStatus::Failed);
        EXPECT_EQ(report->results[0].status, StepResultStatus::Timeout);
        EXPECT_EQ(report->results[1].status, StepResultStatus::Skipped);
        EXPECT_EQ(report->failed, 1);
        EXPECT_EQ(report->skipped, 1);
    }
}

TEST(ScriptRunnerExecTest, CancelMidStepMarksRunningAsSkippedAndFinishesOnce) {
    auto parsed = parse_test_script(R"(
name: Cancel Test
steps:
  - name: Step 1
    send: AT
  - name: Step 2
    send: ATI
  - name: Step 3
    send: AT+CSQ
)");
    ASSERT_TRUE(parsed.ok);

    MockSerialTransport serial;
    FakeClock clock;
    InMemoryFileSystem fs;
    RecordingLogSink log;
    AtEngine engine(serial, clock, fs, log);
    serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });
    auto report = std::make_shared<ScriptReport>();

    ASSERT_TRUE(engine.start(make_test_script_workflow(parsed.script, report)));
    serial.inject_rx("OK\r\n");
    engine.tick();

    // Now on Step 2 (Running)
    EXPECT_EQ(report->results[0].status, StepResultStatus::Pass);
    EXPECT_EQ(report->results[1].status, StepResultStatus::Running);
    EXPECT_EQ(report->results[2].status, StepResultStatus::Pending);

    engine.stop();
    engine.stop();  // Calling stop twice should be a no-op

    EXPECT_EQ(engine.status(), EngineStatus::Cancelled);
    EXPECT_EQ(report->results[0].status, StepResultStatus::Pass);
    EXPECT_EQ(report->results[1].status, StepResultStatus::Skipped);
    EXPECT_EQ(report->results[2].status, StepResultStatus::Skipped);
    EXPECT_EQ(report->passed, 1);
    EXPECT_EQ(report->failed, 0);
    EXPECT_EQ(report->skipped, 2);

    // Ensure summary report was logged only once
    int summary_count = 0;
    for (const auto& entry : log.entries) {
        if (entry.second.find("=== AT Test Script Report ===") != std::string::npos) {
            ++summary_count;
        }
    }
    EXPECT_EQ(summary_count, 1);
}

TEST(ScriptRunnerParseTest, RejectsExpectOkFalseWithoutMatchers) {
    auto res = parse_test_script(R"(
name: Bad Step
steps:
  - name: Never matches
    send: AT
    expect_ok: false
)");
    EXPECT_FALSE(res.ok);
    EXPECT_EQ(res.error_line, 4);
    EXPECT_NE(res.error.find("expect_ok: false"), std::string::npos);
}

TEST(ScriptRunnerExecTest, RetriesAtPingEverySecondThenPassesOrStops) {
    const char* yaml = R"(
name: AT Ping Retry
steps:
  - name: Modem Alive
    send: AT
    timeout: 1000
    retry: 3
    on_fail: stop
  - name: Next Cmd
    send: ATI
)";

    // Case 1: No response for 2 seconds, responds OK on 3rd attempt (retry 2/3)
    {
        auto parsed = parse_test_script(yaml);
        ASSERT_TRUE(parsed.ok);
        MockSerialTransport serial;
        FakeClock clock;
        InMemoryFileSystem fs;
        RecordingLogSink log;
        AtEngine engine(serial, clock, fs, log);
        serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });
        auto report = std::make_shared<ScriptReport>();

        ASSERT_TRUE(engine.start(make_test_script_workflow(parsed.script, report)));
        EXPECT_EQ(serial.tx_text.size(), 1u);

        clock.advance(1001);
        engine.tick();  // Retry 1/3
        EXPECT_EQ(serial.tx_text.size(), 2u);
        EXPECT_EQ(serial.last_tx_text(), "AT\r\n");

        clock.advance(1001);
        engine.tick();  // Retry 2/3
        EXPECT_EQ(serial.tx_text.size(), 3u);

        serial.inject_rx("OK\r\n");
        engine.tick();
        EXPECT_EQ(report->results[0].status, StepResultStatus::Pass);
        EXPECT_EQ(serial.last_tx_text(), "ATI\r\n");

        serial.inject_rx("OK\r\n");
        engine.tick();
        EXPECT_EQ(engine.status(), EngineStatus::Completed);
        EXPECT_TRUE(report->all_passed());
    }

    // Case 2: Never responds -> exhausts 3 retries (4 attempts total) and stops
    {
        auto parsed = parse_test_script(yaml);
        ASSERT_TRUE(parsed.ok);
        MockSerialTransport serial;
        FakeClock clock;
        InMemoryFileSystem fs;
        RecordingLogSink log;
        AtEngine engine(serial, clock, fs, log);
        auto report = std::make_shared<ScriptReport>();

        ASSERT_TRUE(engine.start(make_test_script_workflow(parsed.script, report)));
        for (int i = 0; i < 4; ++i) {
            clock.advance(1001);
            engine.tick();
        }
        EXPECT_EQ(serial.tx_text.size(), 4u);
        EXPECT_EQ(engine.status(), EngineStatus::Failed);
        EXPECT_EQ(report->results[0].status, StepResultStatus::Timeout);
        EXPECT_EQ(report->results[1].status, StepResultStatus::Skipped);
        EXPECT_NE(report->results[0].error_message.find("4 attempts"), std::string::npos);
    }
}

TEST(ScriptRunnerExecTest, SuppressesPerStepConsoleLogsWhenDisabledAndExportsFallbackOutput) {
    const std::string yaml = R"(
name: Quiet Console Test
steps:
  - name: Check ATI
    send: ATI
  - name: Check Signal
    send: AT+CSQ
    regex: '\+CSQ:\s*(\d+),(\d+)'
    print: 'RSSI=$1'
)";
    auto parsed = parse_test_script(yaml);
    ASSERT_TRUE(parsed.ok);

    MockSerialTransport serial;
    FakeClock clock;
    InMemoryFileSystem fs;
    RecordingLogSink log;
    AtEngine engine(serial, clock, fs, log);
    serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });
    auto report = std::make_shared<ScriptReport>();

    ASSERT_TRUE(engine.start(make_test_script_workflow(parsed.script, report, false)));
    clock.advance(15);
    serial.inject_rx("SIM7600E-H\r\nOK\r\n");
    engine.tick();

    clock.advance(20);
    serial.inject_rx("+CSQ: 22,0\r\nOK\r\n");
    engine.tick();

    EXPECT_EQ(engine.status(), EngineStatus::Completed);
    EXPECT_TRUE(report->all_passed());

    // Per-step prints and full multi-line report must not be dumped to console
    EXPECT_FALSE(log.contains("RSSI=22"));
    EXPECT_FALSE(log.contains("=== AT Test Script Report ==="));
    // Concise 1-line finish summary is logged
    EXPECT_TRUE(log.contains("[SCRIPT] Finished: 2 passed, 0 failed, 0 skipped"));

    // Exported text & CSV include last_matched_line fallback for steps without print templates
    const std::string txt = report->format_text();
    EXPECT_NE(txt.find("Input: ATI"), std::string::npos);
    EXPECT_NE(txt.find("Output: SIM7600E-H"), std::string::npos);
    EXPECT_NE(txt.find("(15 ms)"), std::string::npos);

    const std::string csv = report->format_csv();
    EXPECT_NE(csv.find("SIM7600E-H"), std::string::npos);
    EXPECT_NE(csv.find("RSSI=22"), std::string::npos);
}
