/**
 * @file OuchParserTest.cpp
 * @author Andriy Koval
 * @date 2025-02-07
 * 
 * @brief Solution for the given test task.
 * 
 * @copyright Copyright (c) 2025 Andriy Koval
 * 
 * This code is provided for evaluation purposes only as part of a technical assessment.
 */

#include <OuchParser/OuchParser.h>

#include "../src/OuchByteSwap.h"

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <iostream>
#include <variant>
#include <sstream>

using namespace Ouch;
using namespace ::testing;
namespace
{
    bool operator!=(const StreamStats& lhs, const StreamStats& rhs)
    {
        return !(
            std::tie(
                lhs.system_event_counter, lhs.accepted_counter, lhs.replaced_counter, lhs.executed_counter,
                lhs.canceled_counter, lhs.canceled_counter) ==
            std::tie(
                rhs.system_event_counter, rhs.accepted_counter, rhs.replaced_counter, rhs.executed_counter,
                rhs.canceled_counter, rhs.canceled_counter));
    }

    MATCHER_P(MapEquals, expected, "Checks if two stat maps are equal")
    {
        // Check sizes first
        if (arg.size() != expected.size())
        {
            *result_listener << "Stats sizes differ: " << arg.size() << " vs " << expected.size();
            return false;
        }

        for (const auto& [key, value] : expected)
        {
            auto it = arg.find(key);
            if (it == arg.end())
            {
                *result_listener << "Missing stream id: " << key;
                return false;
            }
            if (it->second != value)
            {
                *result_listener << "Stats differ for stream id: " << key;
                return false;
            }
        }

        return true;
    }

    struct PartialMessageLayout
    {
        std::size_t offset{0}; // offset from the start of the message
        std::size_t size{0};   // number of bytes to write to stream
    };
    struct TestOuchMessage
    {
        PacketCaptureHeader packet_header;
        std::variant<SystemEventMessage, AcceptedMessage, ReplacedMessage, ExecutedMessage, CanceledMessage>
            ouch_message;
        std::optional<PartialMessageLayout> partial_spec{std::nullopt};
    };
    using TestOuchMessages = std::vector<TestOuchMessage>;

    const TestOuchMessage kTestAcceptMessage = {
        {42, sizeof(AcceptedMessage)},
        AcceptedMessage{66, PackeType::Sequenced, MessageType::Accepted, 0x1122334455667788, {}}};

    const auto kProtocolExecutedMessage = ExecutedMessage{
        41,
        PackeType::Sequenced,
        MessageType::Executed,
        0x11223344,
        {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D'},
        100,
        200,
        'L',
        300};

    const auto kTestExecutedMessage = TestOuchMessage{{24, sizeof(ExecutedMessage)}, kProtocolExecutedMessage};

    const auto kTestExecutedMessage1_Part1 = TestOuchMessage{
        {24, sizeof(ExecutedMessage)},
        kProtocolExecutedMessage,
        PartialMessageLayout{0, 1}}; // 1 byte in the first record
    const auto kTestExecutedMessage1_Part2 = TestOuchMessage{
        {24, sizeof(ExecutedMessage)},
        kProtocolExecutedMessage,
        PartialMessageLayout{1, sizeof(ExecutedMessage) - 1}}; // 42 bytes in the follow up record

    const auto kTestExecutedMessage2_Part1 = TestOuchMessage{
        {24, sizeof(ExecutedMessage)},
        kProtocolExecutedMessage,
        PartialMessageLayout{0, sizeof(ExecutedMessage) - 1}}; // 42 bytes in the first record
    const auto kTestExecutedMessage2_Part2 = TestOuchMessage{
        {24, sizeof(ExecutedMessage)},
        kProtocolExecutedMessage,
        PartialMessageLayout{sizeof(ExecutedMessage) - 1, 1}}; // 1 byte in the last record

    // Function to extract raw bytes from a variant and append to a vector<char>
    void AppendRawData(std::vector<std::byte>& buffer, const TestOuchMessage& message)
    {
        auto packet_header{message.packet_header};
        const auto& partial_spec = message.partial_spec;

        std::visit(
            [&buffer, &partial_spec, &packet_header](const auto& m)
            {
                using T = std::decay_t<decltype(m)>;
                T msg{m}; // Copy to modify/swap bytes

                // Swap common message fields
                SafeByteswapInplace<std::uint16_t>(&msg.message_length);
                SafeByteswapInplace<std::uint64_t>(&msg.time_stamp);

                // Message-specific handling
                if constexpr (std::is_same_v<T, ExecutedMessage>)
                {
                    SafeByteswapInplace<std::uint32_t>(&msg.executed_shares);
                    SafeByteswapInplace<std::uint32_t>(&msg.executed_price);
                    SafeByteswapInplace<std::uint64_t>(&msg.match_number);
                }

                std::size_t start_offset{0};
                std::size_t bytes_count{sizeof(T)};
                if (partial_spec.has_value())
                {
                    start_offset = partial_spec->offset;
                    bytes_count = partial_spec->size;
                }
                packet_header.packet_length -= sizeof(T) - bytes_count;

                SafeByteswapInplace<std::uint16_t>(&packet_header.stream_identifier);
                SafeByteswapInplace<std::uint32_t>(&packet_header.packet_length);

                // serialize packet header
                const auto rawData1 = reinterpret_cast<const std::byte*>(&packet_header);
                buffer.insert(buffer.end(), rawData1, rawData1 + sizeof(packet_header));

                // serialize OUCH message itself
                auto rawData2 = reinterpret_cast<std::byte*>(&msg) + start_offset;
                buffer.insert(buffer.end(), rawData2, rawData2 + bytes_count);
            },
            message.ouch_message);
    }

    std::istringstream CreateMessageStream(const TestOuchMessages& test_messages)
    {
        std::vector<std::byte> buffer;

        for (const auto& m : test_messages)
        {
            AppendRawData(buffer, m);
        }

        std::string data(reinterpret_cast<char*>(buffer.data()), buffer.size());
        std::istringstream stream(std::move(data), std::ios::binary);

        return stream;
    }
    struct TestParams
    {
        TestOuchMessages test_messages;
        std::map<StreamId, StreamStats> expected_stats;
    };

    class OuchValidMessagesTestFixture : public TestWithParam<TestParams>
    {
    protected:
        void SetUp() override
        {
            TestWithParam<TestParams>::SetUp();

            const auto& params = GetParam();
            stream_ = CreateMessageStream(params.test_messages);
        }

        std::istringstream stream_;
        constexpr static std::size_t kBufferSize = 4096;
    };

    INSTANTIATE_TEST_SUITE_P(
        OuchTestSuite, OuchValidMessagesTestFixture,
        Values(
            TestParams{{kTestAcceptMessage, kTestAcceptMessage}, {{42, StreamStats{0, 2, 0, 0, 0, 0}}}},

            // Test with full records
            TestParams{
                {kTestAcceptMessage, kTestAcceptMessage, kTestExecutedMessage, kTestAcceptMessage,
                 kTestExecutedMessage},
                {
                    {42, StreamStats{0, 3, 0, 0, 0, 0}},  // 3 Accept Messages in stream 42
                    {24, StreamStats{0, 0, 0, 2, 0, 200}} // 2 Executed Messages in stream 24
                }},
            // Test with full records
            TestParams{
                {kTestAcceptMessage, kTestAcceptMessage, kTestExecutedMessage, kTestAcceptMessage,
                 kTestExecutedMessage},
                {
                    {42, StreamStats{0, 3, 0, 0, 0, 0}},  // 3 Accept Messages in stream 42
                    {24, StreamStats{0, 0, 0, 2, 0, 200}} // 2 Executed Messages in stream 24
                }},
            // Test with 2 full executed messages and 2 executed messages splitted into partial records
            TestParams{
                {kTestAcceptMessage, kTestExecutedMessage1_Part1, kTestAcceptMessage, kTestExecutedMessage1_Part2,
                 kTestExecutedMessage, kTestExecutedMessage2_Part1, kTestAcceptMessage, kTestExecutedMessage2_Part2,
                 kTestExecutedMessage},
                {
                    {42, StreamStats{0, 3, 0, 0, 0, 0}},  // 3 Accept Messages in stream 42
                    {24, StreamStats{0, 0, 0, 4, 0, 400}} // 4 Executed Messages in stream 24
                }}));

    TEST_P(OuchValidMessagesTestFixture, ValidOuchMessages)
    {
        const auto& param = GetParam();

        std::map<StreamId, StreamStats> result_stats;
        ASSERT_NO_THROW(result_stats = Ouch::ProcessOuchPacketStream(stream_, kBufferSize));
        EXPECT_THAT(result_stats, MapEquals(param.expected_stats));
    }
}
