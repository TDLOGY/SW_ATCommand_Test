#include "atcore/Parsers.hpp"

#include <gtest/gtest.h>

using namespace atcore;

TEST(ParsersTest, ParsesCgmiAndCgmm) {
    EXPECT_EQ(parse_cgmi("+CGMI: SIMCOM INCORPORATED"), "SIMCOM INCORPORATED");
    EXPECT_EQ(parse_cgmi("No prefix"), std::nullopt);
    EXPECT_EQ(parse_cgmm("+CGMM: A7670C-LASS"), "A7670C-LASS");
    EXPECT_EQ(parse_cgmm("OK"), std::nullopt);
}

TEST(ParsersTest, ParsesAtiLinesAndDetectsManufacturer) {
    DeviceInfo info;
    parse_ati_line("Manufacturer: Quectel", info);
    EXPECT_EQ(info.manufacturer, Manufacturer::Quectel);
    EXPECT_EQ(info.manufacturer_name, "Quectel");

    parse_ati_line("Model: EC200U-CN", info);
    EXPECT_EQ(info.model, "EC200U-CN");

    parse_ati_line("IMEI: 861779065998608", info);
    EXPECT_EQ(info.module_imei, "861779065998608");

    DeviceInfo lynq_info;
    parse_ati_line("LYNQ L511", lynq_info);
    EXPECT_EQ(lynq_info.manufacturer, Manufacturer::Lynq);
}

TEST(ParsersTest, DecodesCnbpHexBands) {
    // Bit 0 (B1), Bit 2 (B3), Bit 37 (B38) => 0x0000002000000005
    auto bands = parse_cnbp_bands("+CNBP: 0x000700000FFF0380,0x0000002000000005,0x0000000000000000");
    ASSERT_TRUE(bands.has_value());
    EXPECT_EQ(bands->fdd, "LTE-FDD: B1 B3 ");
    EXPECT_EQ(bands->tdd, "LTE-TDD: B38 ");

    // Malformed lines must safely return nullopt (no crash)
    EXPECT_EQ(parse_cnbp_bands("+CNBP: 0x01"), std::nullopt);
    EXPECT_EQ(parse_cnbp_bands("+CNBP: bad,nothex"), std::nullopt);
    EXPECT_EQ(parse_cnbp_bands("OK"), std::nullopt);
}

TEST(ParsersTest, ParsesCsqSafely) {
    EXPECT_EQ(parse_csq("+CSQ: 24,0"), 24);
    EXPECT_EQ(parse_csq("+CSQ: 99,99"), 0);
    EXPECT_EQ(parse_csq("+CSQ: 0,0"), 0);
    EXPECT_EQ(parse_csq("+CSQ:"), std::nullopt);
    EXPECT_EQ(parse_csq("+CSQ: abc,def"), std::nullopt);
    EXPECT_EQ(parse_csq("OK"), std::nullopt);
}

TEST(ParsersTest, ParsesImsiAndIccidAndFormatsCsv) {
    EXPECT_EQ(parse_imsi("452040926788582"), "452040926788582");
    EXPECT_EQ(parse_imsi("OK"), std::nullopt);
    EXPECT_EQ(parse_imsi("12345"), std::nullopt);

    EXPECT_EQ(parse_iccid("+ICCID: 89840480009267885823"), "89840480009267885823");
    EXPECT_EQ(parse_iccid("+QCCID: 89840480009267885823"), "89840480009267885823");
    EXPECT_EQ(parse_iccid("89840480009267885823"), "89840480009267885823");
    EXPECT_EQ(parse_iccid("ERROR"), std::nullopt);

    DeviceInfo info;
    info.module_imei = "861779065998608";
    info.sim_imsi = "452040926788582";
    info.sim_iccid = "89840480009267885823";
    EXPECT_EQ(format_sim_imei_csv_row("07/27/2024 5:41 pm", info),
              "07/27/2024 5:41 pm,861779065998608,452040926788582,89840480009267885823\n");
}

TEST(ParsersTest, ParsesCiprxgetAvailableBytes) {
    EXPECT_EQ(parse_ciprxget_avail("+CIPRXGET: 4,0,128"), 128);
    EXPECT_EQ(parse_ciprxget_avail("+CIPRXGET: 4,0,0"), 0);
    EXPECT_EQ(parse_ciprxget_avail("+CIPRXGET: 2,0,4,0"), std::nullopt);
}

TEST(ParsersTest, SanitizesPhoneNumber) {
    // Regression for legacy C# no-op Replace() calls
    EXPECT_EQ(sanitize_phone_number(" (098) 888-8888 "), "098888-8888");
    EXPECT_EQ(sanitize_phone_number("+84 912 345 678"), "+84912345678");
}

TEST(ParsersTest, PreservesOkInsideWordsAndRejectsFalseIccidAndInvalidCsq) {
    EXPECT_EQ(parse_cgmi("+CGMI: NOKIA"), "NOKIA");
    EXPECT_EQ(parse_cgmm("+CGMM: NOKIA-5G OK"), "NOKIA-5G");

    EXPECT_EQ(parse_iccid("+CICCID: 89840480009267885823"), "89840480009267885823");
    EXPECT_EQ(parse_iccid("+CICCID: 8984048000926788582F"), "8984048000926788582F");
    EXPECT_EQ(parse_iccid("+CPIN: READY"), std::nullopt);
    EXPECT_EQ(parse_iccid("Some random text longer than 10"), std::nullopt);

    EXPECT_EQ(parse_csq("+CSQ: 31,0"), 31);
    EXPECT_EQ(parse_csq("+CSQ: 50,0"), std::nullopt);
}

TEST(ParsersTest, ParsesAndFormatsHexBytes) {
    auto bytes = parse_hex_bytes("41 54 0d 0a");
    ASSERT_TRUE(bytes.has_value());
    EXPECT_EQ(*bytes, (std::vector<uint8_t>{0x41, 0x54, 0x0D, 0x0A}));

    auto prefixed = parse_hex_bytes("0x1A, 0xFF");
    ASSERT_TRUE(prefixed.has_value());
    EXPECT_EQ(*prefixed, (std::vector<uint8_t>{0x1A, 0xFF}));

    EXPECT_FALSE(parse_hex_bytes("").has_value());
    EXPECT_FALSE(parse_hex_bytes("41 5").has_value());
    EXPECT_FALSE(parse_hex_bytes("ZZ").has_value());

    EXPECT_EQ(format_hex_bytes("AT\r\n"), "41 54 0D 0A");
}

TEST(ParsersTest, UpdatesLiveTelemetryFromModemLines) {
    DeviceInfo info;
    update_device_info_from_line("+CPIN: READY", info);
    update_device_info_from_line("+CSQ: 24,0", info);
    update_device_info_from_line("+COPS: 0,0,\"Viettel\",7", info);
    update_device_info_from_line("+CPSI: LTE,Online,452-04,0x1234", info);
    update_device_info_from_line("+CGPADDR: 1,10.24.5.12", info);
    update_device_info_from_line("861779065998608", info);

    EXPECT_EQ(info.sim_status, "READY");
    EXPECT_TRUE(info.csq_valid);
    EXPECT_EQ(info.csq, 24);
    EXPECT_EQ(info.operator_name, "Viettel");
    EXPECT_EQ(info.rat, "LTE");
    EXPECT_EQ(info.ip_address, "10.24.5.12");
    EXPECT_EQ(info.module_imei, "861779065998608");
}
