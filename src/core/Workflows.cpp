#include "atcore/Workflows.hpp"

#include "atcore/MqttPacketEncoder.hpp"
#include "atcore/Parsers.hpp"

#include <utility>

namespace atcore {

namespace {

bool contains(const std::string& haystack, const char* needle) {
    return haystack.find(needle) != std::string::npos;
}

void write_sim_imei_csv(WorkflowContext& ctx) {
    if (!ctx.fs || !ctx.clock) return;
    if (!ctx.fs->exists(ctx.csv_path)) {
        ctx.fs->append_text(ctx.csv_path, "Time, Module IMEI, SIM IMEI, SIM ICCID\n");
    }
    const std::string row = format_sim_imei_csv_row(ctx.clock->format_csv_timestamp(), ctx.device);
    ctx.fs->append_text(ctx.csv_path, row);
}

AtStep make_ok_step(
    std::string id,
    std::string cmd,
    int64_t timeout_ms,
    std::string next_step,
    bool error_is_success = false) {
    return AtStep{
        .id = std::move(id),
        .build_tx = [cmd = std::move(cmd)](const WorkflowContext&) {
            return TxPayload::from_text(cmd);
        },
        .timeout_ms = timeout_ms,
        .expect_prompt = false,
        .is_delay_only = false,
        .delay_ms = 0,
        .on_enter = nullptr,
        .on_rx = [next_step = std::move(next_step), error_is_success](const RxEvent& ev, WorkflowContext&) {
            if (contains(ev.text, "OK")) {
                return next_step.empty() ? StepTransition::next() : StepTransition::jump(next_step);
            }
            if (error_is_success && contains(ev.text, "ERROR")) {
                return next_step.empty() ? StepTransition::next() : StepTransition::jump(next_step);
            }
            return StepTransition::stay();
        },
        .on_timeout = nullptr,
    };
}

AtStep make_prompt_step(
    std::string id,
    std::function<TxPayload(const WorkflowContext&)> build_tx,
    int64_t timeout_ms,
    std::string next_step = {}) {
    return AtStep{
        .id = std::move(id),
        .build_tx = std::move(build_tx),
        .timeout_ms = timeout_ms,
        .expect_prompt = true,
        .is_delay_only = false,
        .delay_ms = 0,
        .on_enter = nullptr,
        .on_rx = [next_step = std::move(next_step)](const RxEvent& ev, WorkflowContext&) {
            if (ev.kind == RxEvent::Kind::Prompt || contains(ev.text, ">")) {
                return next_step.empty() ? StepTransition::next() : StepTransition::jump(next_step);
            }
            return StepTransition::stay();
        },
        .on_timeout = nullptr,
    };
}

AtStep make_contains_step(
    std::string id,
    std::function<TxPayload(const WorkflowContext&)> build_tx,
    std::string expected_token,
    int64_t timeout_ms,
    std::string next_step = {}) {
    return AtStep{
        .id = std::move(id),
        .build_tx = std::move(build_tx),
        .timeout_ms = timeout_ms,
        .expect_prompt = false,
        .is_delay_only = false,
        .delay_ms = 0,
        .on_enter = nullptr,
        .on_rx = [expected_token = std::move(expected_token), next_step = std::move(next_step)](
                     const RxEvent& ev, WorkflowContext&) {
            if (contains(ev.text, expected_token.c_str())) {
                return next_step.empty() ? StepTransition::next() : StepTransition::jump(next_step);
            }
            return StepTransition::stay();
        },
        .on_timeout = nullptr,
    };
}

// ---------------------------------------------------------------------------
// MQTT TCP Workflow
// ---------------------------------------------------------------------------
class MqttTcpWorkflow : public StepListWorkflow {
public:
    MqttTcpWorkflow(MqttConfig cfg, std::shared_ptr<MqttSessionHandle> handle, DeviceInitOptions opts)
        : StepListWorkflow("MQTT-TCP", {}), cfg_(std::move(cfg)), handle_(std::move(handle)) {
        auto steps = build_device_init_steps(opts, "tcp_netopen_q");

        steps.push_back(AtStep{
            .id = "tcp_netopen_q",
            .build_tx = [](const WorkflowContext&) { return TxPayload::from_text("AT+NETOPEN?\r\n"); },
            .timeout_ms = 2000,
            .on_rx = [](const RxEvent& ev, WorkflowContext&) {
                if (contains(ev.text, "+NETOPEN: 1")) return StepTransition::jump("tcp_cipclose");
                if (contains(ev.text, "+NETOPEN: 0")) return StepTransition::jump("tcp_netopen");
                return StepTransition::stay();
            },
            .on_timeout = [](WorkflowContext&) { return StepTransition::jump("tcp_netopen"); },
        });

        steps.push_back(make_contains_step(
            "tcp_netopen",
            [](const WorkflowContext&) { return TxPayload::from_text("AT+NETOPEN\r\n"); },
            "+NETOPEN: 0", 20000, "tcp_cipclose"));

        steps.push_back(make_contains_step(
            "tcp_cipclose",
            [](const WorkflowContext&) { return TxPayload::from_text("AT+CIPCLOSE=0\r\n"); },
            "+CIPCLOSE", 20000, "tcp_ciprxget_mode"));

        steps.push_back(make_ok_step(
            "tcp_ciprxget_mode", "AT+CIPRXGET=1\r\n", 2000, "tcp_cipopen"));

        steps.push_back(make_contains_step(
            "tcp_cipopen",
            [this](const WorkflowContext&) {
                return TxPayload::from_text(
                    "AT+CIPOPEN=0,\"TCP\",\"" + cfg_.broker + "\"," + std::to_string(cfg_.port) + "\r\n");
            },
            "+CIPOPEN: 0,0", 20000, "tcp_send_connect_hdr"));

        steps.push_back(make_prompt_step(
            "tcp_send_connect_hdr",
            [this](const WorkflowContext&) {
                connect_pkt_ = encode_connect(cfg_);
                return TxPayload::from_text("AT+CIPSEND=0," + std::to_string(connect_pkt_.size()) + "\r\n");
            },
            2000, "tcp_send_connect_body"));

        steps.push_back(make_contains_step(
            "tcp_send_connect_body",
            [this](const WorkflowContext&) {
                return TxPayload::from_bytes(connect_pkt_, "<MQTT CONNECT>");
            },
            "+CIPSEND:", 5000, "tcp_wait_connack_avail"));

        steps.push_back(AtStep{
            .id = "tcp_wait_connack_avail",
            .build_tx = [](const WorkflowContext&) { return TxPayload::from_text("AT+CIPRXGET=4,0\r\n"); },
            .timeout_ms = 2000,
            .on_rx = [](const RxEvent& ev, WorkflowContext&) {
                auto avail = parse_ciprxget_avail(ev.text);
                if (avail.has_value() && *avail > 0) {
                    return StepTransition::jump("tcp_read_connack");
                }
                return StepTransition::stay();
            },
            .on_timeout = [this](WorkflowContext&) {
                if (connack_retries_ < 10) {
                    ++connack_retries_;
                    return StepTransition::jump("tcp_wait_connack_avail");
                }
                return StepTransition::fail("MQTT CONNACK timeout");
            },
        });

        steps.push_back(AtStep{
            .id = "tcp_read_connack",
            .build_tx = [](const WorkflowContext&) { return TxPayload::from_text("AT+CIPRXGET=2,0,512\r\n"); },
            .timeout_ms = 2000,
            .on_rx = [](const RxEvent& ev, WorkflowContext&) {
                if (ev.kind == RxEvent::Kind::BinaryBlock) {
                    return StepTransition::enter_interactive(
                        "\n-------------------------\nMQTT Connected\n-------------------------\n");
                }
                return StepTransition::stay();
            },
            .on_timeout = nullptr,
        });

        // Interactive Publish
        steps.push_back(make_prompt_step(
            "tcp_pub_hdr",
            [this](const WorkflowContext&) {
                return TxPayload::from_text("AT+CIPSEND=0," + std::to_string(active_pkt_.size()) + "\r\n");
            },
            2000, "tcp_pub_body"));

        steps.push_back(AtStep{
            .id = "tcp_pub_body",
            .build_tx = [this](const WorkflowContext&) {
                return TxPayload::from_bytes(active_pkt_, "<MQTT PUBLISH>");
            },
            .timeout_ms = 5000,
            .on_rx = [](const RxEvent& ev, WorkflowContext&) {
                if (contains(ev.text, "+CIPSEND:")) return StepTransition::enter_interactive();
                return StepTransition::stay();
            },
            .on_timeout = nullptr,
        });

        // Interactive Subscribe
        steps.push_back(make_prompt_step(
            "tcp_sub_hdr",
            [this](const WorkflowContext&) {
                return TxPayload::from_text("AT+CIPSEND=0," + std::to_string(active_pkt_.size()) + "\r\n");
            },
            2000, "tcp_sub_body"));

        steps.push_back(AtStep{
            .id = "tcp_sub_body",
            .build_tx = [this](const WorkflowContext&) {
                return TxPayload::from_bytes(active_pkt_, "<MQTT SUBSCRIBE>");
            },
            .timeout_ms = 5000,
            .on_rx = [](const RxEvent& ev, WorkflowContext&) {
                if (contains(ev.text, "+CIPSEND:")) return StepTransition::enter_interactive();
                return StepTransition::stay();
            },
            .on_timeout = nullptr,
        });

        // Interactive PINGREQ
        steps.push_back(make_prompt_step(
            "tcp_ping_hdr",
            [this](const WorkflowContext&) {
                active_pkt_ = encode_pingreq();
                return TxPayload::from_text("AT+CIPSEND=0," + std::to_string(active_pkt_.size()) + "\r\n");
            },
            2000, "tcp_ping_body"));

        steps.push_back(AtStep{
            .id = "tcp_ping_body",
            .build_tx = [this](const WorkflowContext&) {
                return TxPayload::from_bytes(active_pkt_, "<MQTT PINGREQ>");
            },
            .timeout_ms = 5000,
            .on_rx = [](const RxEvent& ev, WorkflowContext&) {
                if (contains(ev.text, "+CIPSEND:")) return StepTransition::enter_interactive();
                return StepTransition::stay();
            },
            .on_timeout = nullptr,
        });

        // Interactive RX Poll
        steps.push_back(AtStep{
            .id = "tcp_poll_avail",
            .build_tx = [](const WorkflowContext&) { return TxPayload::from_text("AT+CIPRXGET=4,0\r\n"); },
            .timeout_ms = 2000,
            .on_rx = [](const RxEvent& ev, WorkflowContext&) {
                auto avail = parse_ciprxget_avail(ev.text);
                if (!avail.has_value()) return StepTransition::stay();
                return *avail > 0 ? StepTransition::jump("tcp_poll_read")
                                  : StepTransition::enter_interactive();
            },
            .on_timeout = [](WorkflowContext&) { return StepTransition::enter_interactive(); },
        });

        steps.push_back(AtStep{
            .id = "tcp_poll_read",
            .build_tx = [](const WorkflowContext&) { return TxPayload::from_text("AT+CIPRXGET=2,0,512\r\n"); },
            .timeout_ms = 2000,
            .on_rx = [](const RxEvent& ev, WorkflowContext&) {
                if (ev.kind == RxEvent::Kind::BinaryBlock) return StepTransition::enter_interactive();
                return StepTransition::stay();
            },
            .on_timeout = [](WorkflowContext&) { return StepTransition::enter_interactive(); },
        });

        set_steps(std::move(steps));
    }

    void on_enter_interactive(WorkflowContext& ctx) override {
        if (!ctx.clock) return;
        const int64_t now = ctx.clock->now_ms();
        if (!connected_) {
            connected_ = true;
            last_ping_ms_ = now;
        }
        last_poll_ms_ = now;
    }

    std::optional<std::string> poll_interactive(WorkflowContext& /*ctx*/, int64_t now_ms) override {
        if (handle_) {
            if (auto pub = handle_->pop_publish(); pub.has_value() && !pub->topic.empty()) {
                active_pkt_ = encode_publish(*pub, alloc_packet_id());
                last_ping_ms_ = now_ms;
                return "tcp_pub_hdr";
            }
            if (auto sub = handle_->pop_subscribe(); sub.has_value() && !sub->topic.empty()) {
                active_pkt_ = encode_subscribe(*sub, alloc_packet_id());
                last_ping_ms_ = now_ms;
                return "tcp_sub_hdr";
            }
        }
        const int64_t ping_interval_ms = static_cast<int64_t>(cfg_.keep_alive_sec) * 500;
        if (ping_interval_ms > 0 && (now_ms - last_ping_ms_) > ping_interval_ms) {
            last_ping_ms_ = now_ms;
            return "tcp_ping_hdr";
        }
        if ((now_ms - last_poll_ms_) > 2000) {
            last_poll_ms_ = now_ms;
            return "tcp_poll_avail";
        }
        return std::nullopt;
    }

private:
    uint16_t alloc_packet_id() {
        const uint16_t id = next_packet_id_++;
        if (next_packet_id_ == 0) next_packet_id_ = 1;
        return id;
    }

    MqttConfig cfg_;
    std::shared_ptr<MqttSessionHandle> handle_;
    std::vector<uint8_t> connect_pkt_;
    std::vector<uint8_t> active_pkt_;
    uint16_t next_packet_id_ = 1;
    int connack_retries_ = 0;
    bool connected_ = false;
    int64_t last_ping_ms_ = 0;
    int64_t last_poll_ms_ = 0;
};

// ---------------------------------------------------------------------------
// MQTT AT / MQTTS Workflow (Modes 1..4)
// ---------------------------------------------------------------------------
class MqttAtWorkflow : public StepListWorkflow {
public:
    MqttAtWorkflow(MqttConfig cfg, std::shared_ptr<MqttSessionHandle> handle, DeviceInitOptions opts)
        : StepListWorkflow("MQTT-AT", {}), cfg_(std::move(cfg)), handle_(std::move(handle)), opts_(opts) {}

    std::optional<std::string> prepare(WorkflowContext& ctx) override {
        if (!ctx.fs) return "Filesystem unavailable";

        if (cfg_.mode == MqttMode::AtTlsServerAuth || cfg_.mode == MqttMode::AtTlsMutualAuth) {
            auto ca = ctx.fs->read_text(cfg_.ca_file);
            if (!ca.has_value()) return "File CA Not valid: " + cfg_.ca_file;
            ca_data_ = std::move(*ca);
        }
        if (cfg_.mode == MqttMode::AtTlsMutualAuth) {
            auto cert = ctx.fs->read_text(cfg_.client_cert_file);
            auto key = ctx.fs->read_text(cfg_.client_key_file);
            if (!cert.has_value() || !key.has_value()) {
                return "File Cert or Key Not valid!";
            }
            cert_data_ = std::move(*cert);
            key_data_ = std::move(*key);
        }

        build_steps();
        return std::nullopt;
    }

    std::optional<std::string> poll_interactive(WorkflowContext& /*ctx*/, int64_t /*now_ms*/) override {
        if (!handle_) return std::nullopt;
        if (auto pub = handle_->pop_publish(); pub.has_value() && !pub->topic.empty()) {
            pub_req_ = std::move(*pub);
            return "at_pub_topic_hdr";
        }
        if (auto sub = handle_->pop_subscribe(); sub.has_value() && !sub->topic.empty()) {
            sub_req_ = std::move(*sub);
            return "at_sub_topic_hdr";
        }
        return std::nullopt;
    }

private:
    void build_steps() {
        auto steps = build_device_init_steps(opts_, "at_disc");

        steps.push_back(AtStep{
            .id = "at_disc",
            .build_tx = [](const WorkflowContext&) { return TxPayload::from_text("AT+CMQTTDISC=0,60\r\n"); },
            .timeout_ms = 10000,
            .on_rx = [](const RxEvent& ev, WorkflowContext&) {
                if (contains(ev.text, "+CMQTTDISC:") || contains(ev.text, "ERROR")) {
                    return StepTransition::jump("at_rel");
                }
                return StepTransition::stay();
            },
            .on_timeout = nullptr,
        });

        steps.push_back(make_ok_step("at_rel", "AT+CMQTTREL=0\r\n", 5000, "at_stop", true));
        steps.push_back(make_ok_step("at_stop", "AT+CMQTTSTOP\r\n", 5000, "at_start", true));

        const bool is_tls = (cfg_.mode != MqttMode::AtPlain);
        steps.push_back(make_contains_step(
            "at_start",
            [](const WorkflowContext&) { return TxPayload::from_text("AT+CMQTTSTART\r\n"); },
            "+CMQTTSTART: 0", 25000, is_tls ? "at_ssl_ver" : "at_accq_plain"));

        if (!is_tls) {
            steps.push_back(make_ok_step(
                "at_accq_plain",
                "AT+CMQTTACCQ=0,\"" + cfg_.client_id + "\",0\r\n",
                2000,
                cfg_.will_flag ? "at_will_topic_hdr" : "at_connect"));
        } else {
            steps.push_back(make_ok_step(
                "at_ssl_ver", "AT+CSSLCFG=\"sslversion\",0,4\r\n", 2000, "at_ssl_auth"));

            int authmode = 0;
            std::string after_auth = "at_accq_tls";
            if (cfg_.mode == MqttMode::AtTlsServerAuth) {
                authmode = 1;
                after_auth = "at_ca_hdr";
            } else if (cfg_.mode == MqttMode::AtTlsMutualAuth) {
                authmode = 2;
                after_auth = "at_ca_hdr";
            }
            steps.push_back(make_ok_step(
                "at_ssl_auth",
                "AT+CSSLCFG=\"authmode\",0," + std::to_string(authmode) + "\r\n",
                2000, after_auth));

            if (cfg_.mode == MqttMode::AtTlsServerAuth || cfg_.mode == MqttMode::AtTlsMutualAuth) {
                steps.push_back(make_prompt_step(
                    "at_ca_hdr",
                    [this](const WorkflowContext&) {
                        return TxPayload::from_text(
                            "AT+CCERTDOWN=\"CA.pem\"," + std::to_string(ca_data_.size()) + "\r\n");
                    },
                    5000, "at_ca_body"));
                steps.push_back(make_ok_step("at_ca_body", ca_data_, 2000, "at_ca_cfg"));
                steps.push_back(make_ok_step(
                    "at_ca_cfg",
                    "AT+CSSLCFG=\"cacert\",0,\"CA.pem\"\r\n",
                    2000,
                    cfg_.mode == MqttMode::AtTlsMutualAuth ? "at_cert_hdr" : "at_accq_tls"));
            }

            if (cfg_.mode == MqttMode::AtTlsMutualAuth) {
                steps.push_back(make_prompt_step(
                    "at_cert_hdr",
                    [this](const WorkflowContext&) {
                        return TxPayload::from_text(
                            "AT+CCERTDOWN=\"cert.pem\"," + std::to_string(cert_data_.size()) + "\r\n");
                    },
                    5000, "at_cert_body"));
                steps.push_back(make_ok_step("at_cert_body", cert_data_, 2000, "at_cert_cfg"));
                steps.push_back(make_ok_step(
                    "at_cert_cfg", "AT+CSSLCFG=\"clientcert\",0,\"cert.pem\"\r\n", 2000, "at_key_hdr"));

                steps.push_back(make_prompt_step(
                    "at_key_hdr",
                    [this](const WorkflowContext&) {
                        return TxPayload::from_text(
                            "AT+CCERTDOWN=\"key.pem\"," + std::to_string(key_data_.size()) + "\r\n");
                    },
                    5000, "at_key_body"));
                steps.push_back(make_ok_step("at_key_body", key_data_, 2000, "at_key_cfg"));
                steps.push_back(make_ok_step(
                    "at_key_cfg", "AT+CSSLCFG=\"clientkey\",0,\"key.pem\"\r\n", 2000, "at_accq_tls"));
            }

            steps.push_back(make_ok_step(
                "at_accq_tls",
                "AT+CMQTTACCQ=0,\"" + cfg_.client_id + "\",1\r\n",
                2000,
                cfg_.will_flag ? "at_will_topic_hdr" : "at_connect"));
        }

        if (cfg_.will_flag) {
            steps.push_back(make_prompt_step(
                "at_will_topic_hdr",
                [this](const WorkflowContext&) {
                    return TxPayload::from_text(
                        "AT+CMQTTWILLTOPIC=0," + std::to_string(cfg_.will_topic.size()) + "\r\n");
                },
                2000, "at_will_topic_body"));
            steps.push_back(make_ok_step("at_will_topic_body", cfg_.will_topic, 2000, "at_will_msg_hdr"));
            steps.push_back(make_prompt_step(
                "at_will_msg_hdr",
                [this](const WorkflowContext&) {
                    return TxPayload::from_text(
                        "AT+CMQTTWILLMSG=0," + std::to_string(cfg_.will_message.size()) + "," +
                        std::to_string(cfg_.will_qos) + "\r\n");
                },
                2000, "at_will_msg_body"));
            steps.push_back(make_ok_step("at_will_msg_body", cfg_.will_message, 10000, "at_connect"));
        }

        steps.push_back(AtStep{
            .id = "at_connect",
            .build_tx = [this](const WorkflowContext&) {
                std::string cmd = "AT+CMQTTCONNECT=0,\"tcp://" + cfg_.broker + ":" +
                                  std::to_string(cfg_.port) + "\"," +
                                  std::to_string(cfg_.keep_alive_sec) +
                                  (cfg_.clean_session ? ",1" : ",0");
                if (!cfg_.username.empty() && !cfg_.password.empty()) {
                    cmd += ",\"" + cfg_.username + "\",\"" + cfg_.password + "\"";
                }
                cmd += "\r\n";
                return TxPayload::from_text(std::move(cmd));
            },
            .timeout_ms = 5000,
            .on_rx = [](const RxEvent& ev, WorkflowContext&) {
                if (contains(ev.text, "+CMQTTCONNECT: 0,0")) {
                    return StepTransition::enter_interactive(
                        "-------------------------\nMQTT Connected\n-------------------------\n");
                }
                if (contains(ev.text, "+CMQTTCONNECT: 0,") || ev.text == "ERROR") {
                    return StepTransition::fail("MQTT Connect Failed: " + ev.text);
                }
                return StepTransition::stay();
            },
            .on_timeout = nullptr,
        });

        // Interactive Subscribe (includes timeout fix for legacy state 355!)
        steps.push_back(make_prompt_step(
            "at_sub_topic_hdr",
            [this](const WorkflowContext&) {
                return TxPayload::from_text(
                    "AT+CMQTTSUBTOPIC=0," + std::to_string(sub_req_.topic.size()) + "," +
                    std::to_string(sub_req_.qos) + "\r\n");
            },
            2000, "at_sub_topic_body"));
        steps.push_back(make_ok_step(
            "at_sub_topic_body",
            {}, 2000, "at_sub_exec"));
        steps.back().build_tx = [this](const WorkflowContext&) {
            return TxPayload::from_text(sub_req_.topic);
        };
        steps.push_back(AtStep{
            .id = "at_sub_exec",
            .build_tx = [](const WorkflowContext&) { return TxPayload::from_text("AT+CMQTTSUB=0\r\n"); },
            .timeout_ms = 5000,
            .on_rx = [](const RxEvent& ev, WorkflowContext&) {
                if (contains(ev.text, "OK")) return StepTransition::enter_interactive();
                return StepTransition::stay();
            },
            .on_timeout = nullptr,
        });

        // Interactive Publish
        steps.push_back(make_prompt_step(
            "at_pub_topic_hdr",
            [this](const WorkflowContext&) {
                return TxPayload::from_text(
                    "AT+CMQTTTOPIC=0," + std::to_string(pub_req_.topic.size()) + "\r\n");
            },
            2000, "at_pub_topic_body"));
        steps.push_back(make_ok_step("at_pub_topic_body", {}, 2000, "at_pub_payload_hdr"));
        steps.back().build_tx = [this](const WorkflowContext&) {
            return TxPayload::from_text(pub_req_.topic);
        };
        steps.push_back(make_prompt_step(
            "at_pub_payload_hdr",
            [this](const WorkflowContext&) {
                return TxPayload::from_text(
                    "AT+CMQTTPAYLOAD=0," + std::to_string(pub_req_.payload.size()) + "\r\n");
            },
            2000, "at_pub_payload_body"));
        steps.push_back(make_ok_step("at_pub_payload_body", {}, 2000, "at_pub_exec"));
        steps.back().build_tx = [this](const WorkflowContext&) {
            return TxPayload::from_text(pub_req_.payload);
        };
        steps.push_back(AtStep{
            .id = "at_pub_exec",
            .build_tx = [this](const WorkflowContext&) {
                return TxPayload::from_text(
                    "AT+CMQTTPUB=0," + std::to_string(pub_req_.qos) + ",60," +
                    (pub_req_.retained ? "1" : "0") + "\r\n");
            },
            .timeout_ms = 5000,
            .on_rx = [](const RxEvent& ev, WorkflowContext&) {
                if (contains(ev.text, "+CMQTTPUB:")) return StepTransition::enter_interactive();
                return StepTransition::stay();
            },
            .on_timeout = nullptr,
        });

        set_steps(std::move(steps));
    }

    MqttConfig cfg_;
    std::shared_ptr<MqttSessionHandle> handle_;
    DeviceInitOptions opts_;
    std::string ca_data_;
    std::string cert_data_;
    std::string key_data_;
    MqttPublishRequest pub_req_;
    MqttSubscribeRequest sub_req_;
};

}  // namespace

std::vector<AtStep> build_device_init_steps(
    const DeviceInitOptions& opts,
    const std::string& next_step_after_init) {
    std::vector<AtStep> steps;
    const std::string after = next_step_after_init.empty() ? std::string{} : next_step_after_init;

    steps.push_back(AtStep{
        .id = "init_at",
        .build_tx = [](const WorkflowContext&) { return TxPayload::from_text("AT\r\n"); },
        .timeout_ms = 2000,
        .on_rx = [](const RxEvent& ev, WorkflowContext&) {
            return contains(ev.text, "OK") ? StepTransition::jump("init_ate0") : StepTransition::stay();
        },
        .on_timeout = [max_r = opts.max_at_retries](WorkflowContext& ctx) {
            if (ctx.at_retries < max_r) {
                ++ctx.at_retries;
                return StepTransition::jump("init_at");
            }
            return StepTransition::fail("No response to AT");
        },
    });

    steps.push_back(make_ok_step("init_ate0", "ATE0\r\n", 2000, "init_cgsn"));
    steps.push_back(make_ok_step("init_cgsn", "AT+CGSN\r\n", 2000, "init_ati", true));

    steps.push_back(AtStep{
        .id = "init_ati",
        .build_tx = [](const WorkflowContext&) { return TxPayload::from_text("ATI\r\n"); },
        .timeout_ms = 2000,
        .on_rx = [](const RxEvent& ev, WorkflowContext& ctx) {
            parse_ati_line(ev.text, ctx.device);
            return contains(ev.text, "OK") ? StepTransition::jump("init_cpin") : StepTransition::stay();
        },
        .on_timeout = nullptr,
    });

    steps.push_back(AtStep{
        .id = "init_cpin",
        .build_tx = [](const WorkflowContext&) { return TxPayload::from_text("AT+CPIN?\r\n"); },
        .timeout_ms = 2000,
        .on_rx = [](const RxEvent& ev, WorkflowContext&) {
            if (contains(ev.text, "OK")) return StepTransition::jump("init_cimi");
            if (contains(ev.text, "ERROR")) return StepTransition::fail("SIM not ready (+CPIN ERROR)");
            return StepTransition::stay();
        },
        .on_timeout = nullptr,
    });

    steps.push_back(AtStep{
        .id = "init_cimi",
        .build_tx = [](const WorkflowContext&) { return TxPayload::from_text("AT+CIMI\r\n"); },
        .timeout_ms = 2000,
        .on_rx = [](const RxEvent& ev, WorkflowContext& ctx) {
            if (auto imsi = parse_imsi(ev.text); imsi.has_value()) {
                ctx.device.sim_imsi = std::move(*imsi);
            }
            return contains(ev.text, "OK") ? StepTransition::jump("init_iccid") : StepTransition::stay();
        },
        .on_timeout = nullptr,
    });

    steps.push_back(AtStep{
        .id = "init_iccid",
        .build_tx = [](const WorkflowContext& ctx) {
            switch (ctx.device.manufacturer) {
                case Manufacturer::Quectel: return TxPayload::from_text("AT+QCCID\r\n");
                case Manufacturer::Lynq:    return TxPayload::from_text("AT+ICCID\r\n");
                case Manufacturer::Simcom:
                case Manufacturer::NeoWay:  return TxPayload::from_text("AT+CICCID\r\n");
            }
            return TxPayload::from_text("AT+CICCID\r\n");
        },
        .timeout_ms = 2000,
        .on_rx = [log_csv = opts.log_csv](const RxEvent& ev, WorkflowContext& ctx) {
            if (auto iccid = parse_iccid(ev.text); iccid.has_value()) {
                ctx.device.sim_iccid = std::move(*iccid);
                if (log_csv) {
                    write_sim_imei_csv(ctx);
                }
            }
            if (contains(ev.text, "OK")) return StepTransition::jump("init_csq");
            if (contains(ev.text, "ERROR")) return StepTransition::fail("ICCID read failed");
            return StepTransition::stay();
        },
        .on_timeout = nullptr,
    });

    steps.push_back(AtStep{
        .id = "init_csq",
        .build_tx = [](const WorkflowContext&) { return TxPayload::from_text("AT+CSQ\r\n"); },
        .timeout_ms = 2000,
        .on_rx = [max_r = opts.max_csq_retries](const RxEvent& ev, WorkflowContext& ctx) {
            if (auto rssi = parse_csq(ev.text); rssi.has_value()) {
                ctx.device.csq = *rssi;
                if (*rssi == 0 && ctx.csq_retries < max_r) {
                    ++ctx.csq_retries;
                    return StepTransition::retry_after(2000, "init_csq");
                }
            }
            if (contains(ev.text, "OK")) {
                return StepTransition::jump("init_cpsi");
            }
            return StepTransition::stay();
        },
        // Regression fix: legacy state 39 had no timeout!
        .on_timeout = [](WorkflowContext&) {
            return StepTransition::jump("init_cpsi");
        },
    });

    steps.push_back(AtStep{
        .id = "init_cpsi",
        .build_tx = [](const WorkflowContext&) { return TxPayload::from_text("AT+CPSI?\r\n"); },
        .timeout_ms = 2000,
        .on_rx = [after](const RxEvent& ev, WorkflowContext& ctx) {
            if (contains(ev.text, "+CPSI:")) {
                ctx.device.cpsi = ev.text;
            }
            if (contains(ev.text, "OK") || contains(ev.text, "ERROR")) {
                return after.empty() ? StepTransition::complete("Device info complete")
                                     : StepTransition::jump(after);
            }
            return StepTransition::stay();
        },
        // Regression fix: legacy state 43 had no timeout!
        .on_timeout = [after](WorkflowContext&) {
            return after.empty() ? StepTransition::complete("Device info complete (CPSI timeout)")
                                 : StepTransition::jump(after);
        },
    });

    return steps;
}

std::unique_ptr<IWorkflow> make_read_info_workflow(DeviceInitOptions opts) {
    return std::make_unique<StepListWorkflow>(
        "Read Info", build_device_init_steps(opts, {}));
}

std::unique_ptr<IWorkflow> make_usb_esim_workflow(DeviceInitOptions opts) {
    auto steps = build_device_init_steps(opts, "esim_dialmode");
    steps.push_back(make_ok_step("esim_dialmode", "AT+DIALMODE=0\r\n", 2000, "esim_usbnetmode"));
    steps.push_back(AtStep{
        .id = "esim_usbnetmode",
        .build_tx = [](const WorkflowContext&) {
            return TxPayload::from_text("AT$MYCONFIG=\"usbnetmode\",0\r\n");
        },
        .timeout_ms = 2000,
        .on_rx = [](const RxEvent& ev, WorkflowContext&) {
            if (contains(ev.text, "OK")) return StepTransition::complete("USB eSIM configured");
            return StepTransition::stay();
        },
        .on_timeout = nullptr,
    });
    return std::make_unique<StepListWorkflow>("USB eSIM", std::move(steps));
}

std::unique_ptr<IWorkflow> make_send_sms_workflow(SmsRequest req, DeviceInitOptions opts) {
    const std::string clean_phone = sanitize_phone_number(req.phone_number);
    const std::string body = req.message.empty() ? std::string(" ") : req.message;

    auto steps = build_device_init_steps(opts, "sms_cmgf_q");

    auto cmgf_next = std::make_shared<std::string>("sms_cmgf_set");
    steps.push_back(AtStep{
        .id = "sms_cmgf_q",
        .build_tx = [](const WorkflowContext&) { return TxPayload::from_text("AT+CMGF?\r\n"); },
        .timeout_ms = 2000,
        .on_enter = [cmgf_next](WorkflowContext&) { *cmgf_next = "sms_cmgf_set"; },
        .on_rx = [cmgf_next](const RxEvent& ev, WorkflowContext&) {
            if (contains(ev.text, "+CMGF: (0-1)") || contains(ev.text, "+CMGF: 1")) {
                *cmgf_next = "sms_cscs";
            } else if (contains(ev.text, "+CMGF:")) {
                *cmgf_next = "sms_cmgf_set";
            }
            if (contains(ev.text, "OK")) {
                return StepTransition::jump(*cmgf_next);
            }
            return StepTransition::stay();
        },
        .on_timeout = nullptr,
    });

    steps.push_back(make_ok_step("sms_cmgf_set", "AT+CMGF=1\r\n", 2000, "sms_cscs"));
    steps.push_back(make_ok_step("sms_cscs", "AT+CSCS=\"GSM\"\r\n", 2000, "sms_cmgs"));
    steps.push_back(make_prompt_step(
        "sms_cmgs",
        [clean_phone](const WorkflowContext&) {
            return TxPayload::from_text("AT+CMGS=\"" + clean_phone + "\"\r\n");
        },
        2000, "sms_body"));

    steps.push_back(AtStep{
        .id = "sms_body",
        .build_tx = [body](const WorkflowContext&) {
            return TxPayload::from_text(body + "\x1A");
        },
        .timeout_ms = 10000,
        .on_rx = [](const RxEvent& ev, WorkflowContext&) {
            if (contains(ev.text, "OK")) {
                return StepTransition::complete("SMS Sent");
            }
            if (contains(ev.text, "+CMS ERROR:") || ev.text == "ERROR") {
                return StepTransition::fail("SMS Sent Failed: " + ev.text);
            }
            return StepTransition::stay();
        },
        .on_timeout = nullptr,
    });

    return std::make_unique<StepListWorkflow>("Send SMS", std::move(steps));
}

std::unique_ptr<IWorkflow> make_mqtt_tcp_workflow(
    MqttConfig cfg,
    std::shared_ptr<MqttSessionHandle> handle,
    DeviceInitOptions opts) {
    return std::make_unique<MqttTcpWorkflow>(std::move(cfg), std::move(handle), opts);
}

std::unique_ptr<IWorkflow> make_mqtt_at_workflow(
    MqttConfig cfg,
    std::shared_ptr<MqttSessionHandle> handle,
    DeviceInitOptions opts) {
    return std::make_unique<MqttAtWorkflow>(std::move(cfg), std::move(handle), opts);
}

}  // namespace atcore
