#pragma once

#include "atcore/Types.hpp"

#include <cstdint>
#include <vector>

namespace atcore {

// Pure MQTT 3.1.1 (protocol level 4) packet encoder.
std::vector<uint8_t> encode_connect(const MqttConfig& cfg);
std::vector<uint8_t> encode_publish(const MqttPublishRequest& req, uint16_t packet_id = 1);
std::vector<uint8_t> encode_subscribe(const MqttSubscribeRequest& req, uint16_t packet_id = 1);
std::vector<uint8_t> encode_pingreq();

}  // namespace atcore
