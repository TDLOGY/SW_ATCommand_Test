#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace atcore {

enum class Manufacturer {
    Simcom,
    Quectel,
    Lynq,
    NeoWay
};

inline const char* to_string(Manufacturer m) {
    switch (m) {
        case Manufacturer::Simcom:  return "SIMCOM";
        case Manufacturer::Quectel: return "Quectel";
        case Manufacturer::Lynq:    return "LYNQ";
        case Manufacturer::NeoWay:  return "NeoWay";
    }
    return "SIMCOM";
}

enum class LogLevel {
    Tx,
    Rx,
    Info,
    Highlight,
    Error,
    System
};

enum class EngineStatus {
    Idle,
    Running,
    WaitingInteractive,
    Completed,
    Failed,
    Cancelled
};

inline const char* to_string(EngineStatus s) {
    switch (s) {
        case EngineStatus::Idle:               return "Idle";
        case EngineStatus::Running:            return "Running";
        case EngineStatus::WaitingInteractive: return "Interactive";
        case EngineStatus::Completed:          return "Completed";
        case EngineStatus::Failed:             return "Failed";
        case EngineStatus::Cancelled:          return "Cancelled";
    }
    return "Unknown";
}

struct DeviceInfo {
    Manufacturer manufacturer = Manufacturer::Simcom;
    std::string manufacturer_name;
    std::string model;
    std::string module_imei;
    std::string sim_imsi;
    std::string sim_iccid;
    std::string sim_status;
    std::string operator_name;
    std::string rat;
    std::string ip_address;
    int csq = 0;
    bool csq_valid = false;
    std::string cpsi;
};

struct TxPayload {
    std::vector<uint8_t> bytes;
    bool is_binary = false;
    std::string display_text;

    static TxPayload from_text(std::string text) {
        TxPayload p;
        p.bytes.assign(text.begin(), text.end());
        p.is_binary = false;
        p.display_text = std::move(text);
        return p;
    }

    static TxPayload from_bytes(std::vector<uint8_t> raw, std::string label = "") {
        TxPayload p;
        p.bytes = std::move(raw);
        p.is_binary = true;
        p.display_text = label.empty()
            ? ("<binary " + std::to_string(p.bytes.size()) + " bytes>")
            : std::move(label);
        return p;
    }
};

struct RxEvent {
    enum class Kind {
        Line,
        Prompt,
        BinaryBlock
    };

    Kind kind = Kind::Line;
    std::string text;
    std::vector<uint8_t> binary;
};

struct SmsRequest {
    std::string phone_number;
    std::string message;
};

enum class MqttMode {
    TcpRaw = 0,
    AtPlain = 1,
    AtTlsNoVerify = 2,
    AtTlsServerAuth = 3,
    AtTlsMutualAuth = 4
};

struct MqttConfig {
    MqttMode mode = MqttMode::AtPlain;
    std::string broker = "test.mosquitto.org";
    uint16_t port = 1883;
    std::string client_id;
    std::string username;
    std::string password;
    uint16_t keep_alive_sec = 60;
    bool clean_session = true;
    bool will_flag = false;
    std::string will_topic;
    std::string will_message;
    uint8_t will_qos = 1;
    bool will_retained = false;
    std::string ca_file;
    std::string client_cert_file;
    std::string client_key_file;
};

struct MqttPublishRequest {
    std::string topic;
    std::string payload;
    uint8_t qos = 1;
    bool retained = false;
};

struct MqttSubscribeRequest {
    std::string topic;
    uint8_t qos = 1;
};

}  // namespace atcore
