#include "atcore/Workflows.hpp"
#include "fakes/FakeClock.hpp"
#include "fakes/InMemoryFileSystem.hpp"
#include "fakes/MockSerialTransport.hpp"
#include "fakes/RecordingLogSink.hpp"

#include <gtest/gtest.h>

using namespace atcore;
using namespace testfakes;

namespace {

void complete_device_init(
    AtEngine& engine,
    MockSerialTransport& serial,
    const std::string& ati_vendor,
    const std::string& expected_iccid_cmd,
    const std::string& iccid_resp,
    int csq_value = 22) {
    EXPECT_EQ(serial.last_tx_text(), "AT\r\n");
    serial.inject_rx("OK\r\n");
    engine.tick();

    EXPECT_EQ(serial.last_tx_text(), "ATE0\r\n");
    serial.inject_rx("OK\r\n");
    engine.tick();

    EXPECT_EQ(serial.last_tx_text(), "AT+CGSN\r\n");
    serial.inject_rx("861779065998608\r\nOK\r\n");
    engine.tick();

    EXPECT_EQ(serial.last_tx_text(), "ATI\r\n");
    serial.inject_rx("Manufacturer: " + ati_vendor + "\r\nModel: MOD1\r\nIMEI: 861779065998608\r\nOK\r\n");
    engine.tick();

    EXPECT_EQ(serial.last_tx_text(), "AT+CPIN?\r\n");
    serial.inject_rx("+CPIN: READY\r\nOK\r\n");
    engine.tick();

    EXPECT_EQ(serial.last_tx_text(), "AT+CIMI\r\n");
    serial.inject_rx("452040926788582\r\nOK\r\n");
    engine.tick();

    EXPECT_EQ(serial.last_tx_text(), expected_iccid_cmd);
    serial.inject_rx(iccid_resp + "\r\nOK\r\n");
    engine.tick();

    EXPECT_EQ(serial.last_tx_text(), "AT+CSQ\r\n");
    serial.inject_rx("+CSQ: " + std::to_string(csq_value) + ",0\r\nOK\r\n");
    engine.tick();

    EXPECT_EQ(serial.last_tx_text(), "AT+CPSI?\r\n");
    serial.inject_rx("+CPSI: LTE,Online\r\nOK\r\n");
    engine.tick();
}

}  // namespace

TEST(WorkflowsTest, ReadInfoSimcomLogsCsv) {
    MockSerialTransport serial;
    FakeClock clock;
    InMemoryFileSystem fs;
    RecordingLogSink log;
    AtEngine engine(serial, clock, fs, log);
    serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });

    ASSERT_TRUE(engine.start(make_read_info_workflow()));
    complete_device_init(engine, serial, "SIMCOM", "AT+CICCID\r\n", "+ICCID: 89840480009267885823");

    EXPECT_EQ(engine.status(), EngineStatus::Completed);
    EXPECT_EQ(engine.device_info().manufacturer, Manufacturer::Simcom);
    EXPECT_EQ(engine.device_info().model, "MOD1");
    ASSERT_TRUE(fs.exists("sim_imei.csv"));
    EXPECT_NE(fs.files["sim_imei.csv"].find("861779065998608,452040926788582,89840480009267885823"),
              std::string::npos);
}

TEST(WorkflowsTest, ReadInfoSelectsQuectelAndLynqIccidCommands) {
    for (const auto& [vendor, expected_cmd] :
         std::vector<std::pair<std::string, std::string>>{
             {"Quectel", "AT+QCCID\r\n"},
             {"LYNQ", "AT+ICCID\r\n"}}) {
        MockSerialTransport serial;
        FakeClock clock;
        InMemoryFileSystem fs;
        RecordingLogSink log;
        AtEngine engine(serial, clock, fs, log);
        serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });

        ASSERT_TRUE(engine.start(make_read_info_workflow()));
        complete_device_init(engine, serial, vendor, expected_cmd, "89840480009267885823");
        EXPECT_EQ(engine.status(), EngineStatus::Completed);
    }
}

TEST(WorkflowsTest, DeviceInitRetriesCsqOnZeroAndTimesOutCsqAndCpsi) {
    // CSQ retry after 2000ms
    {
        MockSerialTransport serial;
        FakeClock clock;
        InMemoryFileSystem fs;
        RecordingLogSink log;
        AtEngine engine(serial, clock, fs, log);
        serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });

        ASSERT_TRUE(engine.start(make_read_info_workflow()));
        serial.inject_rx("OK\r\n"); engine.tick();  // AT
        serial.inject_rx("OK\r\n"); engine.tick();  // ATE0
        serial.inject_rx("OK\r\n"); engine.tick();  // CGSN
        serial.inject_rx("OK\r\n"); engine.tick();  // ATI
        serial.inject_rx("OK\r\n"); engine.tick();  // CPIN?
        serial.inject_rx("OK\r\n"); engine.tick();  // CIMI
        serial.inject_rx("OK\r\n"); engine.tick();  // CICCID
        EXPECT_EQ(serial.last_tx_text(), "AT+CSQ\r\n");

        serial.inject_rx("+CSQ: 99,99\r\n");
        engine.tick();
        clock.advance(2000);
        engine.tick();
        EXPECT_EQ(serial.last_tx_text(), "AT+CSQ\r\n");

        // Regression: CSQ step MUST time out after 2000ms (legacy hung forever)
        clock.advance(2001);
        engine.tick();
        EXPECT_EQ(serial.last_tx_text(), "AT+CPSI?\r\n");

        // Regression: CPSI step MUST time out after 2000ms (legacy hung forever)
        clock.advance(2001);
        engine.tick();
        EXPECT_EQ(engine.status(), EngineStatus::Completed);
    }
}

TEST(WorkflowsTest, UsbEsimSendsCommandsAndTimesOutInMsNotSeconds) {
    MockSerialTransport serial;
    FakeClock clock;
    InMemoryFileSystem fs;
    RecordingLogSink log;
    AtEngine engine(serial, clock, fs, log);
    serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });

    ASSERT_TRUE(engine.start(make_usb_esim_workflow()));
    complete_device_init(engine, serial, "SIMCOM", "AT+CICCID\r\n", "89840480009267885823");
    EXPECT_EQ(serial.last_tx_text(), "AT+DIALMODE=0\r\n");
    serial.inject_rx("OK\r\n");
    engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT$MYCONFIG=\"usbnetmode\",0\r\n");

    // Regression: timeout must be 2000 ms, NOT 2000 seconds!
    clock.advance(2001);
    engine.tick();
    EXPECT_EQ(engine.status(), EngineStatus::Failed);
}

TEST(WorkflowsTest, SmsSanitizesPhoneSkipsCmgfSetAndHandlesPromptAndTimeout) {
    MockSerialTransport serial;
    FakeClock clock;
    InMemoryFileSystem fs;
    RecordingLogSink log;
    AtEngine engine(serial, clock, fs, log);
    serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });

    ASSERT_TRUE(engine.start(make_send_sms_workflow({" (098) 888-8888 ", ""})));
    complete_device_init(engine, serial, "SIMCOM", "AT+CICCID\r\n", "89840480009267885823");

    EXPECT_EQ(serial.last_tx_text(), "AT+CMGF?\r\n");
    serial.inject_rx("+CMGF: 1\r\nOK\r\n");
    engine.tick();
    // Skipped AT+CMGF=1
    EXPECT_EQ(serial.last_tx_text(), "AT+CSCS=\"GSM\"\r\n");
    serial.inject_rx("OK\r\n");
    engine.tick();

    // Regression: phone number sanitized
    EXPECT_EQ(serial.last_tx_text(), "AT+CMGS=\"098888-8888\"\r\n");
    serial.inject_rx("> ");
    engine.tick();

    // Empty message defaults to " " + Ctrl+Z
    EXPECT_EQ(serial.last_tx_text(), std::string(" \x1A"));
    serial.inject_rx("OK\r\n");
    engine.tick();
    EXPECT_EQ(engine.status(), EngineStatus::Completed);
}

TEST(WorkflowsTest, SmsSetsCmgfWhenZeroAndTimesOutInMs) {
    MockSerialTransport serial;
    FakeClock clock;
    InMemoryFileSystem fs;
    RecordingLogSink log;
    AtEngine engine(serial, clock, fs, log);
    serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });

    ASSERT_TRUE(engine.start(make_send_sms_workflow({"0912345678", "hello"})));
    complete_device_init(engine, serial, "SIMCOM", "AT+CICCID\r\n", "89840480009267885823");

    serial.inject_rx("+CMGF: 0\r\nOK\r\n");
    engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CMGF=1\r\n");
    serial.inject_rx("OK\r\n");
    engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CSCS=\"GSM\"\r\n");
    serial.inject_rx("OK\r\n");
    engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CMGS=\"0912345678\"\r\n");

    // Regression: prompt timeout fires at 2000 ms (not 2000 s)
    clock.advance(2001);
    engine.tick();
    EXPECT_EQ(engine.status(), EngineStatus::Failed);
}

TEST(WorkflowsTest, MqttTcpFullConnectPubSubAndPing) {
    MockSerialTransport serial;
    FakeClock clock;
    InMemoryFileSystem fs;
    RecordingLogSink log;
    AtEngine engine(serial, clock, fs, log);
    serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });

    MqttConfig cfg;
    cfg.mode = MqttMode::TcpRaw;
    cfg.broker = "test.mosquitto.org";
    cfg.port = 1883;
    cfg.client_id = "dev01";
    cfg.keep_alive_sec = 20;
    auto handle = std::make_shared<MqttSessionHandle>();

    ASSERT_TRUE(engine.start(make_mqtt_tcp_workflow(cfg, handle)));
    complete_device_init(engine, serial, "SIMCOM", "AT+CICCID\r\n", "89840480009267885823");

    EXPECT_EQ(serial.last_tx_text(), "AT+NETOPEN?\r\n");
    serial.inject_rx("+NETOPEN: 0\r\n");
    engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+NETOPEN\r\n");
    serial.inject_rx("+NETOPEN: 0\r\n");
    engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CIPCLOSE=0\r\n");
    serial.inject_rx("+CIPCLOSE: 0,0\r\n");
    engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CIPRXGET=1\r\n");
    serial.inject_rx("OK\r\n");
    engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CIPOPEN=0,\"TCP\",\"test.mosquitto.org\",1883\r\n");
    serial.inject_rx("+CIPOPEN: 0,0\r\n");
    engine.tick();
    EXPECT_NE(serial.last_tx_text().find("AT+CIPSEND=0,"), std::string::npos);
    serial.inject_rx(">");
    engine.tick();
    EXPECT_EQ(serial.tx_bytes.back()[0], 0x10);  // MQTT CONNECT
    serial.inject_rx("+CIPSEND: 0,10,10\r\n");
    engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CIPRXGET=4,0\r\n");
    serial.inject_rx("+CIPRXGET: 4,0,4\r\n");
    engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CIPRXGET=2,0,512\r\n");
    const uint8_t connack[] = {'+', 'C', 'I', 'P', 'R', 'X', 'G', 'E', 'T', ':', ' ', '2', ',', '0', ',', '4', ',', '0', '\r', '\n', 0x20, 0x02, 0x00, 0x00};
    serial.inject_rx_bytes(std::vector<uint8_t>(connack, connack + sizeof(connack)));
    engine.tick();
    EXPECT_EQ(engine.status(), EngineStatus::WaitingInteractive);

    // Queue publish
    handle->queue_publish({"t/1", "hello", 1, false});
    engine.tick();
    EXPECT_NE(serial.last_tx_text().find("AT+CIPSEND=0,"), std::string::npos);
    serial.inject_rx(">");
    engine.tick();
    EXPECT_EQ(serial.tx_bytes.back()[0] & 0xF0, 0x30);  // MQTT PUBLISH
    serial.inject_rx("+CIPSEND: 0,5,5\r\n");
    engine.tick();
    EXPECT_EQ(engine.status(), EngineStatus::WaitingInteractive);

    // Advance past keepAlive / 2 (10s) -> PINGREQ
    clock.advance(10001);
    engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CIPSEND=0,2\r\n");
    serial.inject_rx(">");
    engine.tick();
    EXPECT_EQ(serial.tx_bytes.back(), (std::vector<uint8_t>{0xC0, 0x00}));
    serial.inject_rx("+CIPSEND: 0,2,2\r\n");
    engine.tick();
    EXPECT_EQ(engine.status(), EngineStatus::WaitingInteractive);
}

TEST(WorkflowsTest, MqttAtTlsMutualAuthUploadsCertsAndSubTimeoutWorks) {
    MockSerialTransport serial;
    FakeClock clock;
    InMemoryFileSystem fs;
    fs.files["ca.pem"] = "CA-DATA";
    fs.files["cert.pem"] = "CERT-DATA";
    fs.files["key.pem"] = "KEY-DATA";
    RecordingLogSink log;
    AtEngine engine(serial, clock, fs, log);
    serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });

    MqttConfig cfg;
    cfg.mode = MqttMode::AtTlsMutualAuth;
    cfg.broker = "broker.test";
    cfg.port = 8883;
    cfg.client_id = "id123";
    cfg.ca_file = "ca.pem";
    cfg.client_cert_file = "cert.pem";
    cfg.client_key_file = "key.pem";
    auto handle = std::make_shared<MqttSessionHandle>();

    ASSERT_TRUE(engine.start(make_mqtt_at_workflow(cfg, handle)));
    complete_device_init(engine, serial, "SIMCOM", "AT+CICCID\r\n", "89840480009267885823");

    EXPECT_EQ(serial.last_tx_text(), "AT+CMQTTDISC=0,60\r\n");
    serial.inject_rx("ERROR\r\n"); engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CMQTTREL=0\r\n");
    serial.inject_rx("ERROR\r\n"); engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CMQTTSTOP\r\n");
    serial.inject_rx("ERROR\r\n"); engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CMQTTSTART\r\n");
    serial.inject_rx("+CMQTTSTART: 0\r\n"); engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CSSLCFG=\"sslversion\",0,4\r\n");
    serial.inject_rx("OK\r\n"); engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CSSLCFG=\"authmode\",0,2\r\n");
    serial.inject_rx("OK\r\n"); engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CCERTDOWN=\"CA.pem\",7\r\n");
    serial.inject_rx(">"); engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "CA-DATA");
    serial.inject_rx("OK\r\n"); engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CSSLCFG=\"cacert\",0,\"CA.pem\"\r\n");
    serial.inject_rx("OK\r\n"); engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CCERTDOWN=\"cert.pem\",9\r\n");
    serial.inject_rx(">"); engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "CERT-DATA");
    serial.inject_rx("OK\r\n"); engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CSSLCFG=\"clientcert\",0,\"cert.pem\"\r\n");
    serial.inject_rx("OK\r\n"); engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CCERTDOWN=\"key.pem\",8\r\n");
    serial.inject_rx(">"); engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "KEY-DATA");
    serial.inject_rx("OK\r\n"); engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CSSLCFG=\"clientkey\",0,\"key.pem\"\r\n");
    serial.inject_rx("OK\r\n"); engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CMQTTACCQ=0,\"id123\",1\r\n");
    serial.inject_rx("OK\r\n"); engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CMQTTCONNECT=0,\"tcp://broker.test:8883\",60,1\r\n");
    serial.inject_rx("+CMQTTCONNECT: 0,0\r\n"); engine.tick();
    EXPECT_EQ(engine.status(), EngineStatus::WaitingInteractive);

    // Regression: AT+CMQTTSUB=0 (legacy state 355) MUST time out after 5000 ms
    handle->queue_subscribe({"topic/a", 1});
    engine.tick();
    serial.inject_rx(">"); engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "topic/a");
    serial.inject_rx("OK\r\n"); engine.tick();
    EXPECT_EQ(serial.last_tx_text(), "AT+CMQTTSUB=0\r\n");
    clock.advance(5001);
    engine.tick();
    EXPECT_EQ(engine.status(), EngineStatus::Failed);
}

TEST(WorkflowsTest, MqttAtFailsGracefullyWhenCertFileMissing) {
    MockSerialTransport serial;
    FakeClock clock;
    InMemoryFileSystem fs;
    RecordingLogSink log;
    AtEngine engine(serial, clock, fs, log);

    MqttConfig cfg;
    cfg.mode = MqttMode::AtTlsServerAuth;
    cfg.ca_file = "missing.pem";
    auto handle = std::make_shared<MqttSessionHandle>();

    EXPECT_FALSE(engine.start(make_mqtt_at_workflow(cfg, handle)));
    EXPECT_EQ(engine.status(), EngineStatus::Failed);
    EXPECT_TRUE(serial.tx_text.empty());
}

TEST(WorkflowsTest, MqttTcpFailsAfterConnackRetryLimit) {
    MockSerialTransport serial;
    FakeClock clock;
    InMemoryFileSystem fs;
    RecordingLogSink log;
    AtEngine engine(serial, clock, fs, log);
    serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });

    MqttConfig cfg;
    cfg.mode = MqttMode::TcpRaw;
    cfg.broker = "broker.test";
    cfg.port = 1883;
    cfg.client_id = "c1";
    auto handle = std::make_shared<MqttSessionHandle>();

    ASSERT_TRUE(engine.start(make_mqtt_tcp_workflow(cfg, handle)));
    complete_device_init(engine, serial, "SIMCOM", "AT+CICCID\r\n", "89840480009267885823");

    serial.inject_rx("+NETOPEN: 1\r\n"); engine.tick();
    serial.inject_rx("+CIPCLOSE: 0,0\r\n"); engine.tick();
    serial.inject_rx("OK\r\n"); engine.tick();
    serial.inject_rx("+CIPOPEN: 0,0\r\n"); engine.tick();
    serial.inject_rx(">"); engine.tick();
    serial.inject_rx("+CIPSEND: 0,10,10\r\n"); engine.tick();

    EXPECT_EQ(engine.current_step_id(), "tcp_wait_connack_avail");
    // Advance through 11 timeouts (10 retries + final fail) -> must NOT loop forever
    for (int i = 0; i < 11; ++i) {
        clock.advance(2001);
        engine.tick();
    }
    EXPECT_EQ(engine.status(), EngineStatus::Failed);
    EXPECT_NE(engine.last_error().find("CONNACK timeout"), std::string::npos);
}

TEST(WorkflowsTest, MqttAtFailsFastOnNonZeroConnectCodeAndSmsFailsFastOnBareError) {
    // 1. MQTT AT fails immediately on +CMQTTCONNECT: 0,6
    {
        MockSerialTransport serial;
        FakeClock clock;
        InMemoryFileSystem fs;
        RecordingLogSink log;
        AtEngine engine(serial, clock, fs, log);
        serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });

        MqttConfig cfg;
        cfg.mode = MqttMode::AtPlain;
        cfg.broker = "broker.test";
        cfg.port = 1883;
        cfg.client_id = "id1";
        auto handle = std::make_shared<MqttSessionHandle>();

        ASSERT_TRUE(engine.start(make_mqtt_at_workflow(cfg, handle)));
        complete_device_init(engine, serial, "SIMCOM", "AT+CICCID\r\n", "89840480009267885823");
        serial.inject_rx("ERROR\r\n"); engine.tick();
        serial.inject_rx("ERROR\r\n"); engine.tick();
        serial.inject_rx("ERROR\r\n"); engine.tick();
        serial.inject_rx("+CMQTTSTART: 0\r\n"); engine.tick();
        serial.inject_rx("OK\r\n"); engine.tick();
        serial.inject_rx("+CMQTTCONNECT: 0,6\r\n"); engine.tick();

        EXPECT_EQ(engine.status(), EngineStatus::Failed);
        EXPECT_NE(engine.last_error().find("+CMQTTCONNECT: 0,6"), std::string::npos);
    }

    // 2. SMS body fails immediately on bare ERROR
    {
        MockSerialTransport serial;
        FakeClock clock;
        InMemoryFileSystem fs;
        RecordingLogSink log;
        AtEngine engine(serial, clock, fs, log);
        serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });

        ASSERT_TRUE(engine.start(make_send_sms_workflow({"+84912345678", "hi"})));
        complete_device_init(engine, serial, "SIMCOM", "AT+CICCID\r\n", "89840480009267885823");
        serial.inject_rx("+CMGF: 1\r\nOK\r\n"); engine.tick();
        serial.inject_rx("OK\r\n"); engine.tick();
        serial.inject_rx(">"); engine.tick();
        serial.inject_rx("ERROR\r\n"); engine.tick();

        EXPECT_EQ(engine.status(), EngineStatus::Failed);
        EXPECT_NE(engine.last_error().find("SMS Sent Failed"), std::string::npos);
    }
}
