#include "atcore/RxFramer.hpp"

#include <gtest/gtest.h>
#include <string_view>

using atcore::RxEvent;
using atcore::RxFramer;

namespace {
std::vector<RxEvent> feed_str(RxFramer& framer, std::string_view s) {
    return framer.feed(reinterpret_cast<const uint8_t*>(s.data()), s.size());
}
}  // namespace

TEST(RxFramerTest, AssemblesLinesAcrossChunks) {
    RxFramer framer;
    auto e1 = feed_str(framer, "AT+CG");
    EXPECT_TRUE(e1.empty());

    auto e2 = feed_str(framer, "MI\r\nSIM");
    ASSERT_EQ(e2.size(), 1u);
    EXPECT_EQ(e2[0].kind, RxEvent::Kind::Line);
    EXPECT_EQ(e2[0].text, "AT+CGMI");

    auto e3 = feed_str(framer, "COM\r\nOK\n");
    ASSERT_EQ(e3.size(), 2u);
    EXPECT_EQ(e3[0].text, "SIMCOM");
    EXPECT_EQ(e3[1].text, "OK");
}

TEST(RxFramerTest, IgnoresEmptyLines) {
    RxFramer framer;
    auto events = feed_str(framer, "\r\n\r\nOK\r\n\n");
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(events[0].text, "OK");
}

TEST(RxFramerTest, DetectsPromptWithoutNewlineWhenEnabled) {
    RxFramer framer;
    framer.set_expect_prompt(true);

    auto events = feed_str(framer, "> ");
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(events[0].kind, RxEvent::Kind::Prompt);
    EXPECT_EQ(events[0].text, ">");

    auto events2 = feed_str(framer, ">");
    ASSERT_EQ(events2.size(), 1u);
    EXPECT_EQ(events2[0].kind, RxEvent::Kind::Prompt);
}

TEST(RxFramerTest, DoesNotTreatGreaterThanAsPromptWhenDisabled) {
    RxFramer framer;
    framer.set_expect_prompt(false);

    auto e1 = feed_str(framer, "> ");
    EXPECT_TRUE(e1.empty());

    auto e2 = feed_str(framer, "value\r\n");
    ASSERT_EQ(e2.size(), 1u);
    EXPECT_EQ(e2[0].text, "> value");
}

TEST(RxFramerTest, FramesCiprxgetBinaryPayloadAcrossSplits) {
    RxFramer framer;
    auto e1 = feed_str(framer, "+CIPRXGET: 2,0,4,0\r\n\x20\x02");
    EXPECT_TRUE(e1.empty());

    const uint8_t tail[] = {0x00, 0x00, '\r', '\n', 'O', 'K', '\r', '\n'};
    auto e2 = framer.feed(tail, sizeof(tail));
    ASSERT_EQ(e2.size(), 2u);
    EXPECT_EQ(e2[0].kind, RxEvent::Kind::BinaryBlock);
    EXPECT_EQ(e2[0].text, "+CIPRXGET: 2,0,4,0");
    ASSERT_EQ(e2[0].binary.size(), 4u);
    EXPECT_EQ(e2[0].binary[0], 0x20);
    EXPECT_EQ(e2[0].binary[1], 0x02);
    EXPECT_EQ(e2[0].binary[2], 0x00);
    EXPECT_EQ(e2[0].binary[3], 0x00);

    EXPECT_EQ(e2[1].kind, RxEvent::Kind::Line);
    EXPECT_EQ(e2[1].text, "OK");
}

TEST(RxFramerTest, ResetClearsPartialState) {
    RxFramer framer;
    feed_str(framer, "PARTIAL");
    framer.reset();
    auto events = feed_str(framer, "OK\r\n");
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(events[0].text, "OK");
}

TEST(RxFramerTest, RejectsOversizedCiprxgetLength) {
    RxFramer framer;
    auto events = feed_str(framer, "+CIPRXGET: 2,0,999999999,0\r\nOK\r\n");
    ASSERT_EQ(events.size(), 2u);
    EXPECT_EQ(events[0].kind, RxEvent::Kind::Line);
    EXPECT_EQ(events[0].text, "+CIPRXGET: 2,0,999999999,0");
    EXPECT_EQ(events[1].kind, RxEvent::Kind::Line);
    EXPECT_EQ(events[1].text, "OK");
}

TEST(RxFramerTest, BoundsLineBufferWithoutNewline) {
    RxFramer framer;
    std::string flood(20000, 'A');
    auto e1 = feed_str(framer, flood);
    ASSERT_GE(e1.size(), 1u);
    EXPECT_EQ(e1[0].kind, RxEvent::Kind::Line);
    EXPECT_EQ(e1[0].text.size(), 16384u);

    auto e2 = feed_str(framer, "\r\nOK\r\n");
    ASSERT_EQ(e2.size(), 2u);
    EXPECT_EQ(e2[1].text, "OK");
}
