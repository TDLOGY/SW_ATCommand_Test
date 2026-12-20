#pragma once

#include "atcore/Interfaces.hpp"
#include "atcore/RxFramer.hpp"
#include "atcore/Types.hpp"

#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace atcore {

struct StepTransition {
    enum class Kind {
        Stay,
        Next,
        Jump,
        RetryAfter,
        EnterInteractive,
        Complete,
        Fail
    };

    Kind kind = Kind::Stay;
    std::string target_step;
    int64_t delay_ms = 0;
    std::string message;

    static StepTransition stay() { return {Kind::Stay, {}, 0, {}}; }
    static StepTransition next() { return {Kind::Next, {}, 0, {}}; }
    static StepTransition jump(std::string step_id) {
        return {Kind::Jump, std::move(step_id), 0, {}};
    }
    static StepTransition retry_after(int64_t ms, std::string step_id = {}) {
        return {Kind::RetryAfter, std::move(step_id), ms, {}};
    }
    static StepTransition enter_interactive(std::string msg = {}) {
        return {Kind::EnterInteractive, {}, 0, std::move(msg)};
    }
    static StepTransition complete(std::string msg = {}) {
        return {Kind::Complete, {}, 0, std::move(msg)};
    }
    static StepTransition fail(std::string msg) {
        return {Kind::Fail, {}, 0, std::move(msg)};
    }
};

struct WorkflowContext {
    DeviceInfo device;
    IFileSystem* fs = nullptr;
    IClock* clock = nullptr;
    ILogSink* log = nullptr;
    std::string csv_path = "sim_imei.csv";
    int at_retries = 0;
    int csq_retries = 0;
};

struct AtStep {
    std::string id;
    std::function<TxPayload(const WorkflowContext&)> build_tx;
    int64_t timeout_ms = 2000;
    bool expect_prompt = false;
    bool is_delay_only = false;
    int64_t delay_ms = 0;
    std::function<void(WorkflowContext&)> on_enter;
    std::function<StepTransition(const RxEvent&, WorkflowContext&)> on_rx;
    std::function<StepTransition(WorkflowContext&)> on_timeout;
};

class IWorkflow {
public:
    virtual ~IWorkflow() = default;
    virtual std::string name() const = 0;
    virtual std::string initial_step_id() const = 0;
    virtual const AtStep* find_step(const std::string& id) const = 0;
    virtual std::string next_step_id(const std::string& current_id) const = 0;
    virtual std::optional<std::string> prepare(WorkflowContext& /*ctx*/) { return std::nullopt; }
    virtual void on_enter_interactive(WorkflowContext& /*ctx*/) {}
    virtual std::optional<std::string> poll_interactive(WorkflowContext& /*ctx*/, int64_t /*now_ms*/) {
        return std::nullopt;
    }
    virtual void on_finish(EngineStatus /*status*/, const std::string& /*message*/, WorkflowContext& /*ctx*/) {}
};

class StepListWorkflow : public IWorkflow {
public:
    explicit StepListWorkflow(std::string workflow_name, std::vector<AtStep> steps);

    std::string name() const override { return name_; }
    std::string initial_step_id() const override;
    const AtStep* find_step(const std::string& id) const override;
    std::string next_step_id(const std::string& current_id) const override;

protected:
    void set_steps(std::vector<AtStep> steps);

private:
    std::string name_;
    std::vector<AtStep> steps_;
};

class AtEngine {
public:
    AtEngine(ISerialTransport& serial, IClock& clock, IFileSystem& fs, ILogSink& log);
    ~AtEngine();

    AtEngine(const AtEngine&) = delete;
    AtEngine& operator=(const AtEngine&) = delete;

    bool start(std::unique_ptr<IWorkflow> workflow);
    void stop();
    void reset(bool clear_device_info = false);
    bool send_raw(std::string_view cmd);
    bool send_bytes(const std::vector<uint8_t>& bytes, std::string_view display_label = "");

    // Thread-safe RX ingress (may be called from serial background thread).
    void on_serial_rx(const uint8_t* data, size_t len);

    // Runs RX framing, step dispatch, timeout guards, delays, and interactive polling.
    void tick();

    EngineStatus status() const;
    std::string active_workflow_name() const;
    const std::string& current_step_id() const { return current_step_id_; }
    const std::string& last_error() const { return last_error_; }
    const DeviceInfo& device_info() const { return ctx_.device; }
    void set_csv_path(std::string path) { ctx_.csv_path = std::move(path); }

private:
    struct FsmImpl;

    void enter_step(const std::string& step_id);
    void apply_transition(const StepTransition& tr);
    void finish_workflow(EngineStatus final_status, const std::string& message);
    void handle_rx_event(const RxEvent& ev);
    void handle_waiting_tick();
    void handle_delay_tick();
    void handle_interactive_tick();

    ISerialTransport& serial_;
    IClock& clock_;
    IFileSystem& fs_;
    ILogSink& log_;

    std::mutex rx_mutex_;
    std::vector<uint8_t> rx_queue_;
    RxFramer framer_;

    std::unique_ptr<IWorkflow> workflow_;
    WorkflowContext ctx_;
    std::unique_ptr<FsmImpl> fsm_;
    std::string current_step_id_;
    std::string last_error_;

    int64_t step_start_ms_ = 0;
    int64_t deadline_ms_ = 0;
    int64_t delay_until_ms_ = 0;
    std::string delay_target_step_;
};

}  // namespace atcore
