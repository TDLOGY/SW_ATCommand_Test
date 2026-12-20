#include "atcore/XmlConfig.hpp"
#include "fakes/InMemoryFileSystem.hpp"

#include <gtest/gtest.h>

using namespace atcore;
using testfakes::InMemoryFileSystem;

TEST(XmlConfigTest, LoadsLegacyConfigFormat) {
    InMemoryFileSystem fs;
    fs.files["config.xml"] =
        R"(<?xml version="1.0" encoding="utf-8"?>
<Configuration>
  <Serial>
    <Port>COM8 </Port>
    <Baudrate>115200</Baudrate>
  </Serial>
  <Command>AT+QGPSCFG=?|AT+GPSINIT=2|AT+QGPS=1|AT+CMQSUB=0,&quot;mytopic&quot;,1|AT+GCAP||||||||||</Command>
</Configuration>)";

    auto cfg = load_xml_config(fs, "config.xml");
    EXPECT_EQ(cfg.port, "COM8");
    EXPECT_EQ(cfg.baudrate, 115200);
    EXPECT_EQ(cfg.user_commands[0], "AT+QGPSCFG=?");
    EXPECT_EQ(cfg.user_commands[1], "AT+GPSINIT=2");
    EXPECT_EQ(cfg.user_commands[3], R"(AT+CMQSUB=0,"mytopic",1)");
    EXPECT_EQ(cfg.user_commands[4], "AT+GCAP");
    EXPECT_EQ(cfg.user_commands[13], "");
}

TEST(XmlConfigTest, CreatesDefaultConfigWhenMissing) {
    InMemoryFileSystem fs;
    auto cfg = load_xml_config(fs, "config.xml");
    EXPECT_EQ(cfg.port, "COM1");
    EXPECT_EQ(cfg.baudrate, 115200);
    EXPECT_TRUE(fs.exists("config.xml"));
}

TEST(XmlConfigTest, RoundTripsWithSpecialXmlCharacters) {
    InMemoryFileSystem fs;
    AppConfig out;
    out.port = "/dev/ttyUSB2";
    out.baudrate = 921600;
    out.user_commands[0] = R"(AT+CMQSUB=0,"a&b<c>",1)";
    out.user_commands[13] = "AT+CPSI?";

    ASSERT_TRUE(save_xml_config(fs, "config.xml", out));
    auto loaded = load_xml_config(fs, "config.xml");
    EXPECT_EQ(loaded.port, "/dev/ttyUSB2");
    EXPECT_EQ(loaded.baudrate, 921600);
    EXPECT_EQ(loaded.user_commands[0], R"(AT+CMQSUB=0,"a&b<c>",1)");
    EXPECT_EQ(loaded.user_commands[13], "AT+CPSI?");
}
