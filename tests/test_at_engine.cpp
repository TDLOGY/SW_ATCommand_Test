#include "atcore/AtEngine.hpp"
#include "fakes/FakeClock.hpp"
#include "fakes/InMemoryFileSystem.hpp"
#include "fakes/MockSerialTransport.hpp"
#include "fakes/RecordingLogSink.hpp"

#include <atomic>
#include <gtest/gtest.h>
#include <thread>

using namespace atcore;
using namespace testfakes;

TEST(AtEngineTest, ExecutesStepsAndHandlesTimeoutInMilliseconds) {
    MockSerialTransport serial;
    FakeClock clock;
    InMemoryFileSystem fs;
    RecordingLogSink log;
    AtEngine engine(serial, clock, fs, log);
    serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });

    std::vector<AtStep> steps;
    steps.push_back(AtStep{
        .id = "s1",
        .build_tx = [](const WorkflowContext&) { return TxPayload::from_text("AT\r\n"); },
        .timeout_ms = 500,
        .on_rx = [](const RxEvent& ev, WorkflowContext&) {
            if (ev.text.find("OK") != std::string::npos) return StepTransition::next();
            return StepTransition::stay();
        },
        .on_timeout = nullptr,
    });
    steps.push_back(AtStep{
        .id = "s2",
        .build_tx = [](const WorkflowContext&) { return TxPayload::from_text("ATE0\r\n"); },
        .timeout_ms = 1000,
        .on_rx = [](const RxEvent& ev, WorkflowContext&) {
            if (ev.text.find("OK") != std::string::npos) return StepTransition::complete("done");
            return StepTransition::stay();
        },
        .on_timeout = nullptr,
    });

    ASSERT_TRUE(engine.start(std::make_unique<StepListWorkflow>("Test", std::move(steps))));
    EXPECT_EQ(engine.status(), EngineStatus::Running);
    EXPECT_EQ(serial.last_tx_text(), "AT\r\n");

    clock.advance(499);
    engine.tick();
    EXPECT_EQ(engine.status(), EngineStatus::Running);

    serial.inject_rx("OK\r\n");
    engine.tick();
    EXPECT_EQ(engine.current_step_id(), "s2");
    EXPECT_EQ(serial.last_tx_text(), "ATE0\r\n");

    // Exceed s2's 1000 ms timeout -> Failed
    clock.advance(1001);
    engine.tick();
    EXPECT_EQ(engine.status(), EngineStatus::Failed);
    EXPECT_NE(engine.last_error().find("Timeout"), std::string::npos);
}

TEST(AtEngineTest, SupportsRetryAfterDelayAndStop) {
    MockSerialTransport serial;
    FakeClock clock;
    InMemoryFileSystem fs;
    RecordingLogSink log;
    AtEngine engine(serial, clock, fs, log);
    serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });

    int attempts = 0;
    std::vector<AtStep> steps;
    steps.push_back(AtStep{
        .id = "poll",
        .build_tx = [&](const WorkflowContext&) {
            ++attempts;
            return TxPayload::from_text("AT+CSQ\r\n");
        },
        .timeout_ms = 2000,
        .on_rx = [](const RxEvent& ev, WorkflowContext&) {
            if (ev.text == "+CSQ: 0,0") return StepTransition::retry_after(2000, "poll");
            if (ev.text == "OK") return StepTransition::complete();
            return StepTransition::stay();
        },
        .on_timeout = nullptr,
    });

    ASSERT_TRUE(engine.start(std::make_unique<StepListWorkflow>("Poll", std::move(steps))));
    EXPECT_EQ(attempts, 1);

    serial.inject_rx("+CSQ: 0,0\r\n");
    engine.tick();
    clock.advance(1999);
    engine.tick();
    EXPECT_EQ(attempts, 1);

    clock.advance(1);
    engine.tick();
    EXPECT_EQ(attempts, 2);

    engine.stop();
    EXPECT_EQ(engine.status(), EngineStatus::Cancelled);
}

TEST(AtEngineTest, HandlesDisconnectedSendRawGracefully) {
    MockSerialTransport serial;
    serial.force_open(false);
    FakeClock clock;
    InMemoryFileSystem fs;
    RecordingLogSink log;
    AtEngine engine(serial, clock, fs, log);

    EXPECT_FALSE(engine.send_raw("AT\r\n"));
    EXPECT_TRUE(log.contains_level(LogLevel::Error, "not connected"));
}

TEST(AtEngineTest, ConcurrentRxIngressIsThreadSafe) {
    MockSerialTransport serial;
    FakeClock clock;
    InMemoryFileSystem fs;
    RecordingLogSink log;
    AtEngine engine(serial, clock, fs, log);

    int lines_seen = 0;
    std::vector<AtStep> steps;
    steps.push_back(AtStep{
        .id = "sink",
        .build_tx = [](const WorkflowContext&) { return TxPayload::from_text("AT\r\n"); },
        .timeout_ms = 5000,
        .on_rx = [&](const RxEvent& ev, WorkflowContext&) {
            if (ev.kind == RxEvent::Kind::Line) ++lines_seen;
            return lines_seen >= 200 ? StepTransition::complete() : StepTransition::stay();
        },
        .on_timeout = nullptr,
    });
    ASSERT_TRUE(engine.start(std::make_unique<StepListWorkflow>("Stress", std::move(steps))));

    std::atomic<bool> producer_done{false};
    std::thread producer([&] {
        const std::string line = "LINE_DATA\r\n";
        for (int i = 0; i < 200; ++i) {
            engine.on_serial_rx(reinterpret_cast<const uint8_t*>(line.data()), line.size());
        }
        producer_done = true;
    });

    while (!producer_done || engine.status() == EngineStatus::Running) {
        engine.tick();
        if (producer_done && lines_seen >= 200) break;
    }
    producer.join();

    EXPECT_EQ(engine.status(), EngineStatus::Completed);
    EXPECT_EQ(lines_seen, 200);
}

TEST(AtEngineTest, ResetAndRestartCleanlyFromEveryState) {
    MockSerialTransport serial;
    FakeClock clock;
    InMemoryFileSystem fs;
    RecordingLogSink log;
    AtEngine engine(serial, clock, fs, log);
    serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });

    auto make_two_step_wf = []() {
        std::vector<AtStep> steps;
        steps.push_back(AtStep{
            .id = "s1",
            .build_tx = [](const WorkflowContext&) { return TxPayload::from_text("AT\r\n"); },
            .timeout_ms = 500,
            .on_rx = [](const RxEvent& ev, WorkflowContext& ctx) {
                if (ev.text == "OK") {
                    ctx.device.model = "TEST_MODEL";
                    return StepTransition::next();
                }
                return StepTransition::stay();
            },
        });
        steps.push_back(AtStep{
            .id = "s2",
            .build_tx = [](const WorkflowContext&) { return TxPayload::from_text("ATI\r\n"); },
            .timeout_ms = 500,
            .on_rx = [](const RxEvent& ev, WorkflowContext&) {
                if (ev.text == "OK") return StepTransition::complete("Done");
                return StepTransition::stay();
            },
        });
        return std::make_unique<StepListWorkflow>("TwoStep", std::move(steps));
    };

    // 1. Start and reset mid-run with clear_device_info = true
    ASSERT_TRUE(engine.start(make_two_step_wf()));
    serial.inject_rx("OK\r\n");
    engine.tick();
    EXPECT_EQ(engine.current_step_id(), "s2");
    EXPECT_EQ(engine.device_info().model, "TEST_MODEL");

    engine.reset(true);
    EXPECT_EQ(engine.status(), EngineStatus::Idle);
    EXPECT_TRUE(engine.active_workflow_name().empty());
    EXPECT_TRUE(engine.current_step_id().empty());
    EXPECT_TRUE(engine.device_info().model.empty());

    // 2. Restart cleanly after reset and run to completion
    ASSERT_TRUE(engine.start(make_two_step_wf()));
    serial.inject_rx("OK\r\n");
    engine.tick();
    EXPECT_EQ(engine.current_step_id(), "s2");
    serial.inject_rx("OK\r\n");
    engine.tick();
    EXPECT_EQ(engine.status(), EngineStatus::Completed);

    // 3. Reset from Completed -> Idle -> restart after disconnect/reconnect
    engine.reset(true);
    EXPECT_EQ(engine.status(), EngineStatus::Idle);
    serial.close();
    EXPECT_FALSE(engine.start(make_two_step_wf()));
    EXPECT_EQ(engine.status(), EngineStatus::Failed);

    serial.open("MOCK", 115200);
    engine.reset(false);
    EXPECT_EQ(engine.status(), EngineStatus::Idle);
    ASSERT_TRUE(engine.start(make_two_step_wf()));
    EXPECT_EQ(engine.status(), EngineStatus::Running);
    EXPECT_EQ(engine.current_step_id(), "s1");
}

TEST(AtEngineTest, CapsRxQueueAndIgnoresEmptySendRaw) {
    MockSerialTransport serial;
    FakeClock clock;
    InMemoryFileSystem fs;
    RecordingLogSink log;
    AtEngine engine(serial, clock, fs, log);
    serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });

    EXPECT_FALSE(engine.send_raw(""));
    EXPECT_FALSE(log.contains("COM Write Error!"));

    std::vector<AtStep> steps;
    steps.push_back(AtStep{
        .id = "wait_ok",
        .build_tx = [](const WorkflowContext&) { return TxPayload::from_text("AT\r\n"); },
        .timeout_ms = 500,
        .on_rx = [](const RxEvent& ev, WorkflowContext&) {
            return (ev.text == "OK") ? StepTransition::complete("Done") : StepTransition::stay();
        },
    });
    ASSERT_TRUE(engine.start(std::make_unique<StepListWorkflow>("FloodTest", std::move(steps))));

    // Flood > 1 MiB before tick() to exercise queue cap, then append OK
    std::string chunk(65536, 'X');
    for (int i = 0; i < 20; ++i) {
        serial.inject_rx(chunk);
    }
    serial.inject_rx("\r\nOK\r\n");
    engine.tick();

    EXPECT_EQ(engine.status(), EngineStatus::Completed);
}

TEST(AtEngineTest, ExitsImmediatelyIfPortClosedMidWorkflow) {
    MockSerialTransport serial;
    FakeClock clock;
    InMemoryFileSystem fs;
    RecordingLogSink log;
    AtEngine engine(serial, clock, fs, log);

    std::vector<AtStep> steps;
    steps.push_back(AtStep{
        .id = "s1",
        .build_tx = [](const WorkflowContext&) { return TxPayload::from_text("AT\r\n"); },
        .timeout_ms = 5000,
        .on_rx = [](const RxEvent&, WorkflowContext&) { return StepTransition::stay(); },
    });
    ASSERT_TRUE(engine.start(std::make_unique<StepListWorkflow>("DisconnectTest", std::move(steps))));
    EXPECT_EQ(engine.status(), EngineStatus::Running);

    serial.close();
    engine.tick();

    EXPECT_EQ(engine.status(), EngineStatus::Failed);
    EXPECT_EQ(engine.last_error(), "Serial port disconnected");
}
