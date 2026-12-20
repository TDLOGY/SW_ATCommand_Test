#include "atcore/MqttPacketEncoder.hpp"

#include <gtest/gtest.h>

using namespace atcore;

TEST(MqttPacketsTest, EncodesMinimalConnectPacket) {
    MqttConfig cfg;
    cfg.client_id = "abc";
    cfg.keep_alive_sec = 60;
    cfg.clean_session = true;

    auto pkt = encode_connect(cfg);
    // Fixed header: CONNECT (0x10), remaining len = 10 (var hdr) + 2+3 (clientId) = 15 (0x0F)
    // Variable header: 00 04 'M' 'Q' 'T' 'T', level 0x04, flags 0x02 (clean session), keepalive 0x00 0x3C
    // Payload: 00 03 'a' 'b' 'c'
    const std::vector<uint8_t> expected = {
        0x10, 0x0F,
        0x00, 0x04, 'M', 'Q', 'T', 'T',
        0x04, 0x02,
        0x00, 0x3C,
        0x00, 0x03, 'a', 'b', 'c'
    };
    EXPECT_EQ(pkt, expected);
}

TEST(MqttPacketsTest, EncodesConnectWithWillAndCredentials) {
    MqttConfig cfg;
    cfg.client_id = "d1";
    cfg.keep_alive_sec = 300;  // 0x012C
    cfg.clean_session = false;
    cfg.will_flag = true;
    cfg.will_qos = 1;
    cfg.will_retained = true;
    cfg.will_topic = "w/t";
    cfg.will_message = "bye";
    cfg.username = "u";
    cfg.password = "p";

    auto pkt = encode_connect(cfg);
    ASSERT_GE(pkt.size(), 12u);
    EXPECT_EQ(pkt[0], 0x10);
    // flags: username(0x80)|password(0x40)|willRetain(0x20)|willQos1(0x08)|willFlag(0x04) = 0xEC
    EXPECT_EQ(pkt[9], 0xEC);
    EXPECT_EQ(pkt[10], 0x01);
    EXPECT_EQ(pkt[11], 0x2C);
    // Remaining length = 10 + (2+2) + (2+3) + (2+3) + (2+1) + (2+1) = 30
    EXPECT_EQ(pkt[1], 30);
    EXPECT_EQ(pkt.size(), 32u);
}

TEST(MqttPacketsTest, EncodesPublishQos0AndQos1) {
    MqttPublishRequest q0;
    q0.topic = "t";
    q0.payload = "hi";
    q0.qos = 0;
    q0.retained = false;
    const std::vector<uint8_t> expected_q0 = {
        0x30, 0x05,
        0x00, 0x01, 't',
        'h', 'i'
    };
    EXPECT_EQ(encode_publish(q0, 7), expected_q0);

    MqttPublishRequest q1;
    q1.topic = "t";
    q1.payload = "hi";
    q1.qos = 1;
    q1.retained = true;
    // header: 0x30 | (1 << 1) | 0x01 = 0x33
    const std::vector<uint8_t> expected_q1 = {
        0x33, 0x07,
        0x00, 0x01, 't',
        0x00, 0x07,
        'h', 'i'
    };
    EXPECT_EQ(encode_publish(q1, 7), expected_q1);
}

TEST(MqttPacketsTest, EncodesPublishMultiByteRemainingLength) {
    MqttPublishRequest req;
    req.topic = "a";
    req.payload = std::string(200, 'X');
    req.qos = 0;
    auto pkt = encode_publish(req);
    // remaining = 2 + 1 + 200 = 203 -> 0xCB 0x01
    ASSERT_GE(pkt.size(), 3u);
    EXPECT_EQ(pkt[0], 0x30);
    EXPECT_EQ(pkt[1], 0xCB);
    EXPECT_EQ(pkt[2], 0x01);
    EXPECT_EQ(pkt.size(), 206u);
}

TEST(MqttPacketsTest, EncodesSubscribeAndPingReq) {
    MqttSubscribeRequest sub;
    sub.topic = "a/b";
    sub.qos = 1;
    const std::vector<uint8_t> expected_sub = {
        0x82, 0x08,
        0x00, 0x05,
        0x00, 0x03, 'a', '/', 'b',
        0x01
    };
    EXPECT_EQ(encode_subscribe(sub, 5), expected_sub);

    const std::vector<uint8_t> expected_ping = {0xC0, 0x00};
    EXPECT_EQ(encode_pingreq(), expected_ping);
}
