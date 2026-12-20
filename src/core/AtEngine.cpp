#include "atcore/AtEngine.hpp"
#include "atcore/Parsers.hpp"

#include <boost/sml.hpp>

#include <algorithm>
#include <deque>
#include <utility>
#include <variant>

namespace atcore {

namespace sml = boost::sml;

namespace {

// Lifecycle states managed by boost::ext::sml
struct st_idle {};
struct st_waiting_rx {};
struct st_delaying {};
struct st_interactive {};
struct st_completed {};
struct st_failed {};
struct st_cancelled {};

// Lifecycle events
struct ev_begin_step {};
struct ev_begin_delay {};
struct ev_enter_interactive {};
struct ev_complete {};
struct ev_fail {};
struct ev_cancel {};
struct ev_reset {};
struct ev_rx {
    RxEvent event;
};
struct ev_tick {};

using FsmEvent = std::variant<
    ev_begin_step,
    ev_begin_delay,
    ev_enter_interactive,
    ev_complete,
    ev_fail,
    ev_cancel,
    ev_reset,
    ev_rx,
    ev_tick>;

struct EngineCallbacks {
    std::function<void(const RxEvent&)> on_rx;
    std::function<void()> on_waiting_tick;
    std::function<void()> on_delay_tick;
    std::function<void()> on_interactive_tick;
};

struct AtEngineFsmTable {
    auto operator()() const {
        using namespace sml;

        auto dispatch_rx = [](const ev_rx& e, EngineCallbacks& cb) {
            if (cb.on_rx) cb.on_rx(e.event);
        };
        auto tick_waiting = [](EngineCallbacks& cb) {
            if (cb.on_waiting_tick) cb.on_waiting_tick();
        };
        auto tick_delay = [](EngineCallbacks& cb) {
            if (cb.on_delay_tick) cb.on_delay_tick();
        };
        auto tick_interactive = [](EngineCallbacks& cb) {
            if (cb.on_interactive_tick) cb.on_interactive_tick();
        };

        return make_transition_table(
            // Start / Restart / Reset transitions
            *state<st_idle>        + event<ev_begin_step>        = state<st_waiting_rx>,
            state<st_idle>         + event<ev_begin_delay>       = state<st_delaying>,
            state<st_idle>         + event<ev_fail>              = state<st_failed>,
            state<st_idle>         + event<ev_complete>          = state<st_completed>,
            state<st_idle>         + event<ev_reset>             = state<st_idle>,

            state<st_completed>    + event<ev_begin_step>        = state<st_waiting_rx>,
            state<st_completed>    + event<ev_begin_delay>       = state<st_delaying>,
            state<st_completed>    + event<ev_fail>              = state<st_failed>,
            state<st_completed>    + event<ev_complete>          = state<st_completed>,
            state<st_completed>    + event<ev_reset>             = state<st_idle>,

            state<st_failed>       + event<ev_begin_step>        = state<st_waiting_rx>,
            state<st_failed>       + event<ev_begin_delay>       = state<st_delaying>,
            state<st_failed>       + event<ev_fail>              = state<st_failed>,
            state<st_failed>       + event<ev_complete>          = state<st_completed>,
            state<st_failed>       + event<ev_reset>             = state<st_idle>,

            state<st_cancelled>    + event<ev_begin_step>        = state<st_waiting_rx>,
            state<st_cancelled>    + event<ev_begin_delay>       = state<st_delaying>,
            state<st_cancelled>    + event<ev_fail>              = state<st_failed>,
            state<st_cancelled>    + event<ev_complete>          = state<st_completed>,
            state<st_cancelled>    + event<ev_reset>             = state<st_idle>,

            // Waiting for AT response / prompt / binary block
            state<st_waiting_rx>   + event<ev_rx>                / dispatch_rx,
            state<st_waiting_rx>   + event<ev_tick>              / tick_waiting,
            state<st_waiting_rx>   + event<ev_begin_step>        = state<st_waiting_rx>,
            state<st_waiting_rx>   + event<ev_begin_delay>       = state<st_delaying>,
            state<st_waiting_rx>   + event<ev_enter_interactive> = state<st_interactive>,
            state<st_waiting_rx>   + event<ev_complete>          = state<st_completed>,
            state<st_waiting_rx>   + event<ev_fail>              = state<st_failed>,
            state<st_waiting_rx>   + event<ev_cancel>            = state<st_cancelled>,
            state<st_waiting_rx>   + event<ev_reset>             = state<st_idle>,

            // Non-blocking retry / script DELAY state
            state<st_delaying>     + event<ev_tick>              / tick_delay,
            state<st_delaying>     + event<ev_begin_step>        = state<st_waiting_rx>,
            state<st_delaying>     + event<ev_begin_delay>       = state<st_delaying>,
            state<st_delaying>     + event<ev_complete>          = state<st_completed>,
            state<st_delaying>     + event<ev_fail>              = state<st_failed>,
            state<st_delaying>     + event<ev_cancel>            = state<st_cancelled>,
            state<st_delaying>     + event<ev_reset>             = state<st_idle>,

            // Interactive loop (e.g., MQTT connected awaiting PUB/SUB/PING/poll)
            state<st_interactive>  + event<ev_tick>              / tick_interactive,
            state<st_interactive>  + event<ev_begin_step>        = state<st_waiting_rx>,
            state<st_interactive>  + event<ev_begin_delay>       = state<st_delaying>,
            state<st_interactive>  + event<ev_complete>          = state<st_completed>,
            state<st_interactive>  + event<ev_fail>              = state<st_failed>,
            state<st_interactive>  + event<ev_cancel>            = state<st_cancelled>,
            state<st_interactive>  + event<ev_reset>             = state<st_idle>
        );
    }
};

std::string strip_cr(std::string_view sv) {
    std::string out;
    out.reserve(sv.size());
    for (char c : sv) {
        if (c != '\r') out.push_back(c);
    }
    return out;
}

}  // namespace

struct AtEngine::FsmImpl {
    EngineCallbacks callbacks;
    sml::sm<AtEngineFsmTable> sm;
    std::deque<FsmEvent> queue;
    bool dispatching = false;

    explicit FsmImpl(EngineCallbacks cb)
        : callbacks(std::move(cb)), sm(callbacks) {}

    void post(FsmEvent ev) {
        queue.push_back(std::move(ev));
        if (dispatching) return;
        dispatching = true;
        while (!queue.empty()) {
            FsmEvent next = std::move(queue.front());
            queue.pop_front();
            std::visit([this](const auto& e) { sm.process_event(e); }, next);
        }
        dispatching = false;
    }

    void clear_pending() {
        queue.clear();
    }
};

StepListWorkflow::StepListWorkflow(std::string workflow_name, std::vector<AtStep> steps)
    : name_(std::move(workflow_name)), steps_(std::move(steps)) {}

std::string StepListWorkflow::initial_step_id() const {
    return steps_.empty() ? std::string{} : steps_.front().id;
}

const AtStep* StepListWorkflow::find_step(const std::string& id) const {
    for (const auto& step : steps_) {
        if (step.id == id) return &step;
    }
    return nullptr;
}

std::string StepListWorkflow::next_step_id(const std::string& current_id) const {
    for (size_t i = 0; i + 1 < steps_.size(); ++i) {
        if (steps_[i].id == current_id) {
            return steps_[i + 1].id;
        }
    }
    return {};
}

void StepListWorkflow::set_steps(std::vector<AtStep> steps) {
    steps_ = std::move(steps);
}

AtEngine::AtEngine(ISerialTransport& serial, IClock& clock, IFileSystem& fs, ILogSink& log)
    : serial_(serial), clock_(clock), fs_(fs), log_(log) {
    ctx_.fs = &fs_;
    ctx_.clock = &clock_;
    ctx_.log = &log_;

    EngineCallbacks cb;
    cb.on_rx = [this](const RxEvent& ev) { handle_rx_event(ev); };
    cb.on_waiting_tick = [this]() { handle_waiting_tick(); };
    cb.on_delay_tick = [this]() { handle_delay_tick(); };
    cb.on_interactive_tick = [this]() { handle_interactive_tick(); };
    fsm_ = std::make_unique<FsmImpl>(std::move(cb));
}

AtEngine::~AtEngine() = default;

EngineStatus AtEngine::status() const {
    using namespace sml;
    if (fsm_->sm.is(state<st_waiting_rx>) || fsm_->sm.is(state<st_delaying>)) {
        return EngineStatus::Running;
    }
    if (fsm_->sm.is(state<st_interactive>)) {
        return EngineStatus::WaitingInteractive;
    }
    if (fsm_->sm.is(state<st_completed>)) {
        return EngineStatus::Completed;
    }
    if (fsm_->sm.is(state<st_failed>)) {
        return EngineStatus::Failed;
    }
    if (fsm_->sm.is(state<st_cancelled>)) {
        return EngineStatus::Cancelled;
    }
    return EngineStatus::Idle;
}

std::string AtEngine::active_workflow_name() const {
    return workflow_ ? workflow_->name() : std::string{};
}

bool AtEngine::start(std::unique_ptr<IWorkflow> workflow) {
    if (!workflow) return false;

    if (status() == EngineStatus::Running || status() == EngineStatus::WaitingInteractive) {
        stop();
    }

    if (serial_.is_open()) {
        serial_.flush_rx();
    }

    {
        std::lock_guard<std::mutex> lock(rx_mutex_);
        rx_queue_.clear();
    }
    framer_.reset();
    framer_.set_expect_prompt(false);

    last_error_.clear();
    current_step_id_.clear();
    delay_target_step_.clear();
    step_start_ms_ = 0;
    deadline_ms_ = 0;
    delay_until_ms_ = 0;
    ctx_.at_retries = 0;
    ctx_.csq_retries = 0;

    fsm_->clear_pending();
    fsm_->post(ev_reset{});

    workflow_ = std::move(workflow);

    if (auto err = workflow_->prepare(ctx_); err.has_value()) {
        finish_workflow(EngineStatus::Failed, *err);
        return false;
    }

    if (!serial_.is_open()) {
        finish_workflow(EngineStatus::Failed, "Serial port is not connected");
        return false;
    }

    const std::string init_id = workflow_->initial_step_id();
    if (init_id.empty()) {
        finish_workflow(EngineStatus::Completed, "Empty workflow");
        return true;
    }

    enter_step(init_id);
    return status() != EngineStatus::Failed;
}

void AtEngine::stop() {
    const auto st = status();
    if (st == EngineStatus::Running || st == EngineStatus::WaitingInteractive) {
        framer_.set_expect_prompt(false);
        delay_target_step_.clear();
        deadline_ms_ = 0;
        delay_until_ms_ = 0;
        fsm_->clear_pending();
        fsm_->post(ev_cancel{});
        if (workflow_) {
            workflow_->on_finish(EngineStatus::Cancelled, "Cancelled by user", ctx_);
        }
        log_.log(LogLevel::System, "Stopped.\n");
    }
}

void AtEngine::reset(bool clear_device_info) {
    if (status() == EngineStatus::Running || status() == EngineStatus::WaitingInteractive) {
        stop();
    }

    {
        std::lock_guard<std::mutex> lock(rx_mutex_);
        rx_queue_.clear();
    }
    framer_.reset();
    framer_.set_expect_prompt(false);

    workflow_.reset();
    current_step_id_.clear();
    last_error_.clear();
    delay_target_step_.clear();
    step_start_ms_ = 0;
    deadline_ms_ = 0;
    delay_until_ms_ = 0;
    ctx_.at_retries = 0;
    ctx_.csq_retries = 0;
    if (clear_device_info) {
        ctx_.device = DeviceInfo{};
    }

    fsm_->clear_pending();
    fsm_->post(ev_reset{});
}

bool AtEngine::send_raw(std::string_view cmd) {
    if (cmd.empty()) return false;
    if (status() == EngineStatus::Running || status() == EngineStatus::WaitingInteractive) {
        stop();
    }
    if (!serial_.is_open()) {
        log_.log(LogLevel::Error, std::string(cmd) + "\nCOM Port is not connected!\n");
        return false;
    }

    log_.log(LogLevel::Tx, strip_cr(cmd));
    const bool ok = serial_.write(reinterpret_cast<const uint8_t*>(cmd.data()), cmd.size());
    if (!ok) {
        log_.log(LogLevel::Error, "COM Write Error!\n");
    }
    return ok;
}

bool AtEngine::send_bytes(const std::vector<uint8_t>& bytes, std::string_view display_label) {
    if (!serial_.is_open()) {
        log_.log(LogLevel::Error, "COM Port is not connected!\n");
        return false;
    }
    if (!display_label.empty()) {
        log_.log(LogLevel::Tx, display_label);
    }
    const bool ok = serial_.write(bytes.data(), bytes.size());
    if (!ok) {
        log_.log(LogLevel::Error, "COM Write Error!\n");
    }
    return ok;
}

void AtEngine::on_serial_rx(const uint8_t* data, size_t len) {
    if (!data || len == 0) return;
    constexpr size_t kMaxRxQueueBytes = 1024 * 1024;
    std::lock_guard<std::mutex> lock(rx_mutex_);
    if (rx_queue_.size() + len > kMaxRxQueueBytes) {
        const size_t keep = (len < kMaxRxQueueBytes) ? (kMaxRxQueueBytes - len) : 0;
        if (keep == 0) {
            rx_queue_.clear();
        } else if (rx_queue_.size() > keep) {
            rx_queue_.erase(rx_queue_.begin(),
                            rx_queue_.begin() + static_cast<std::ptrdiff_t>(rx_queue_.size() - keep));
        }
    }
    const size_t copy_len = std::min(len, kMaxRxQueueBytes);
    rx_queue_.insert(rx_queue_.end(), data + (len - copy_len), data + len);
}

void AtEngine::tick() {
    if ((status() == EngineStatus::Running || status() == EngineStatus::WaitingInteractive) &&
        !serial_.is_open()) {
        finish_workflow(EngineStatus::Failed, "Serial port disconnected");
        return;
    }

    std::vector<uint8_t> local_rx;
    {
        std::lock_guard<std::mutex> lock(rx_mutex_);
        if (!rx_queue_.empty()) {
            local_rx.swap(rx_queue_);
        }
    }

    if (!local_rx.empty()) {
        std::string display(reinterpret_cast<const char*>(local_rx.data()), local_rx.size());
        log_.log(LogLevel::Rx, strip_cr(display));

        auto events = framer_.feed(local_rx.data(), local_rx.size());
        for (const auto& ev : events) {
            if (ev.kind == RxEvent::Kind::Line && !ev.text.empty()) {
                update_device_info_from_line(ev.text, ctx_.device);
            }
            if (status() == EngineStatus::Running) {
                fsm_->post(ev_rx{ev});
            }
        }
    }

    fsm_->post(ev_tick{});
}

void AtEngine::enter_step(const std::string& step_id) {
    if (!workflow_) {
        finish_workflow(EngineStatus::Failed, "No active workflow");
        return;
    }

    const AtStep* step = workflow_->find_step(step_id);
    if (!step) {
        finish_workflow(EngineStatus::Failed, "Unknown step: " + step_id);
        return;
    }

    current_step_id_ = step->id;
    step_start_ms_ = clock_.now_ms();

    if (step->on_enter) {
        step->on_enter(ctx_);
    }

    if (step->is_delay_only) {
        framer_.set_expect_prompt(false);
        delay_until_ms_ = step_start_ms_ + std::max<int64_t>(0, step->delay_ms);
        delay_target_step_ = workflow_->next_step_id(step->id);
        fsm_->post(ev_begin_delay{});
        return;
    }

    framer_.set_expect_prompt(step->expect_prompt);
    const int64_t effective_timeout = std::max<int64_t>(100, step->timeout_ms);
    deadline_ms_ = step_start_ms_ + effective_timeout;

    if (step->build_tx) {
        TxPayload payload = step->build_tx(ctx_);
        if (!payload.bytes.empty()) {
            if (!payload.display_text.empty()) {
                log_.log(LogLevel::Tx, strip_cr(payload.display_text));
            }
            if (!serial_.is_open() || !serial_.write(payload.bytes.data(), payload.bytes.size())) {
                finish_workflow(EngineStatus::Failed, "Serial write failed on step: " + step->id);
                return;
            }
        }
    }

    fsm_->post(ev_begin_step{});
}

void AtEngine::handle_rx_event(const RxEvent& ev) {
    if (!workflow_) return;
    const AtStep* step = workflow_->find_step(current_step_id_);
    if (!step || !step->on_rx) return;

    StepTransition tr = step->on_rx(ev, ctx_);
    apply_transition(tr);
}

void AtEngine::handle_waiting_tick() {
    if (!workflow_) return;
    if (clock_.now_ms() <= deadline_ms_) return;

    const AtStep* step = workflow_->find_step(current_step_id_);
    if (!step) {
        finish_workflow(EngineStatus::Failed, "Timeout on missing step");
        return;
    }

    if (step->on_timeout) {
        StepTransition tr = step->on_timeout(ctx_);
        apply_transition(tr);
    } else {
        finish_workflow(EngineStatus::Failed, "Timeout waiting for step: " + step->id);
    }
}

void AtEngine::handle_delay_tick() {
    if (!workflow_) return;
    if (clock_.now_ms() < delay_until_ms_) return;

    std::string target = std::move(delay_target_step_);
    delay_target_step_.clear();
    if (target.empty()) {
        finish_workflow(EngineStatus::Completed, "Completed");
    } else {
        enter_step(target);
    }
}

void AtEngine::handle_interactive_tick() {
    if (!workflow_) return;
    auto next_step = workflow_->poll_interactive(ctx_, clock_.now_ms());
    if (next_step.has_value() && !next_step->empty()) {
        enter_step(*next_step);
    }
}

void AtEngine::apply_transition(const StepTransition& tr) {
    switch (tr.kind) {
        case StepTransition::Kind::Stay:
            break;

        case StepTransition::Kind::Next: {
            std::string next_id = workflow_ ? workflow_->next_step_id(current_step_id_) : std::string{};
            if (next_id.empty()) {
                finish_workflow(EngineStatus::Completed, tr.message);
            } else {
                enter_step(next_id);
            }
            break;
        }

        case StepTransition::Kind::Jump:
            if (tr.target_step.empty()) {
                finish_workflow(EngineStatus::Completed, tr.message);
            } else {
                enter_step(tr.target_step);
            }
            break;

        case StepTransition::Kind::RetryAfter: {
            framer_.set_expect_prompt(false);
            delay_until_ms_ = clock_.now_ms() + std::max<int64_t>(0, tr.delay_ms);
            delay_target_step_ = tr.target_step.empty() ? current_step_id_ : tr.target_step;
            fsm_->post(ev_begin_delay{});
            break;
        }

        case StepTransition::Kind::EnterInteractive:
            framer_.set_expect_prompt(false);
            if (!tr.message.empty()) {
                log_.log(LogLevel::Highlight, tr.message);
            }
            if (workflow_) {
                workflow_->on_enter_interactive(ctx_);
            }
            fsm_->post(ev_enter_interactive{});
            break;

        case StepTransition::Kind::Complete:
            finish_workflow(EngineStatus::Completed, tr.message);
            break;

        case StepTransition::Kind::Fail:
            finish_workflow(EngineStatus::Failed, tr.message.empty() ? "Step failed" : tr.message);
            break;
    }
}

void AtEngine::finish_workflow(EngineStatus final_status, const std::string& message) {
    framer_.set_expect_prompt(false);
    delay_target_step_.clear();
    deadline_ms_ = 0;
    delay_until_ms_ = 0;
    if (final_status == EngineStatus::Failed) {
        last_error_ = message;
        log_.log(LogLevel::Error, "Error: " + message + "\n");
        fsm_->post(ev_fail{});
    } else if (final_status == EngineStatus::Completed) {
        if (!message.empty()) {
            log_.log(LogLevel::System, message + "\n");
        }
        fsm_->post(ev_complete{});
    } else if (final_status == EngineStatus::Cancelled) {
        fsm_->post(ev_cancel{});
    }

    if (workflow_) {
        workflow_->on_finish(final_status, message, ctx_);
    }
}

}  // namespace atcore
