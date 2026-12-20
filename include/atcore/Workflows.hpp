#pragma once

#include "atcore/AtEngine.hpp"
#include "atcore/Types.hpp"

#include <memory>
#include <mutex>
#include <optional>
#include <queue>
#include <string>
#include <vector>

namespace atcore {

struct DeviceInitOptions {
    int max_at_retries = 3;
    int max_csq_retries = 10;
    bool log_csv = true;
};

class MqttSessionHandle {
public:
    void queue_publish(MqttPublishRequest req) {
        std::lock_guard<std::mutex> lock(mutex_);
        pending_pubs_.push(std::move(req));
    }

    void queue_subscribe(MqttSubscribeRequest req) {
        std::lock_guard<std::mutex> lock(mutex_);
        pending_subs_.push(std::move(req));
    }

    std::optional<MqttPublishRequest> pop_publish() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (pending_pubs_.empty()) return std::nullopt;
        auto req = std::move(pending_pubs_.front());
        pending_pubs_.pop();
        return req;
    }

    std::optional<MqttSubscribeRequest> pop_subscribe() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (pending_subs_.empty()) return std::nullopt;
        auto req = std::move(pending_subs_.front());
        pending_subs_.pop();
        return req;
    }

    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        pending_pubs_ = {};
        pending_subs_ = {};
    }

private:
    std::mutex mutex_;
    std::queue<MqttPublishRequest> pending_pubs_;
    std::queue<MqttSubscribeRequest> pending_subs_;
};

std::vector<AtStep> build_device_init_steps(
    const DeviceInitOptions& opts,
    const std::string& next_step_after_init);

std::unique_ptr<IWorkflow> make_read_info_workflow(DeviceInitOptions opts = {});
std::unique_ptr<IWorkflow> make_usb_esim_workflow(DeviceInitOptions opts = {});
std::unique_ptr<IWorkflow> make_send_sms_workflow(SmsRequest req, DeviceInitOptions opts = {});

std::unique_ptr<IWorkflow> make_mqtt_tcp_workflow(
    MqttConfig cfg,
    std::shared_ptr<MqttSessionHandle> handle,
    DeviceInitOptions opts = {});

std::unique_ptr<IWorkflow> make_mqtt_at_workflow(
    MqttConfig cfg,
    std::shared_ptr<MqttSessionHandle> handle,
    DeviceInitOptions opts = {});

}  // namespace atcore
