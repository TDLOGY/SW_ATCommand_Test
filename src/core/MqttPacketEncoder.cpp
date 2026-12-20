#include "atcore/MqttPacketEncoder.hpp"

#include <string_view>

namespace atcore {

namespace {

void append_u16_be(std::vector<uint8_t>& out, uint16_t v) {
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>(v & 0xFF));
}

void append_utf8_string(std::vector<uint8_t>& out, std::string_view s) {
    append_u16_be(out, static_cast<uint16_t>(s.size()));
    out.insert(out.end(), s.begin(), s.end());
}

void append_remaining_length(std::vector<uint8_t>& out, size_t length) {
    do {
        uint8_t encoded = static_cast<uint8_t>(length % 128);
        length /= 128;
        if (length > 0) {
            encoded |= 0x80;
        }
        out.push_back(encoded);
    } while (length > 0);
}

std::vector<uint8_t> build_packet(uint8_t fixed_header, const std::vector<uint8_t>& body) {
    std::vector<uint8_t> pkt;
    pkt.reserve(1 + 4 + body.size());
    pkt.push_back(fixed_header);
    append_remaining_length(pkt, body.size());
    pkt.insert(pkt.end(), body.begin(), body.end());
    return pkt;
}

}  // namespace

std::vector<uint8_t> encode_connect(const MqttConfig& cfg) {
    std::vector<uint8_t> body;

    // Protocol Name "MQTT" + Level 4 (3.1.1)
    append_utf8_string(body, "MQTT");
    body.push_back(0x04);

    uint8_t flags = 0;
    if (cfg.clean_session) {
        flags |= 0x02;
    }
    if (cfg.will_flag) {
        flags |= 0x04;
        flags |= static_cast<uint8_t>((cfg.will_qos & 0x03) << 3);
        if (cfg.will_retained) {
            flags |= 0x20;
        }
    }
    const bool has_user = !cfg.username.empty();
    const bool has_pass = !cfg.password.empty();
    if (has_user) {
        flags |= 0x80;
        if (has_pass) {
            flags |= 0x40;
        }
    }

    body.push_back(flags);
    append_u16_be(body, cfg.keep_alive_sec);

    // Payload
    append_utf8_string(body, cfg.client_id);
    if (cfg.will_flag) {
        append_utf8_string(body, cfg.will_topic);
        append_utf8_string(body, cfg.will_message);
    }
    if (has_user) {
        append_utf8_string(body, cfg.username);
        if (has_pass) {
            append_utf8_string(body, cfg.password);
        }
    }

    return build_packet(0x10, body);
}

std::vector<uint8_t> encode_publish(const MqttPublishRequest& req, uint16_t packet_id) {
    uint8_t header = 0x30;
    const uint8_t qos = req.qos & 0x03;
    header |= static_cast<uint8_t>(qos << 1);
    if (req.retained) {
        header |= 0x01;
    }

    std::vector<uint8_t> body;
    append_utf8_string(body, req.topic);
    if (qos > 0) {
        append_u16_be(body, packet_id);
    }
    body.insert(body.end(), req.payload.begin(), req.payload.end());

    return build_packet(header, body);
}

std::vector<uint8_t> encode_subscribe(const MqttSubscribeRequest& req, uint16_t packet_id) {
    std::vector<uint8_t> body;
    append_u16_be(body, packet_id);
    append_utf8_string(body, req.topic);
    body.push_back(req.qos & 0x03);
    return build_packet(0x82, body);
}

std::vector<uint8_t> encode_pingreq() {
    return {0xC0, 0x00};
}

}  // namespace atcore
