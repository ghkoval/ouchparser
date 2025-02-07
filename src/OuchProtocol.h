#pragma once

#include <array>
#include <cstdint>
#include <istream>
#include <limits>
#include <map>
#include <optional>
#include <span>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace Ouch
{

/**
 * @brief Packet Capture Header
 *
 * | Offset (bytes) | Size (bytes) | Type              | Description        |
 * |----------------|--------------|-------------------|--------------------|
 * | 0              | 2            | Unsigned Integer  | Stream Identifier  |
 * | 2              | 4            | Unsigned Integer  | Packet Length      |
 */
#pragma pack(push, 2)

    using StreamId = std::uint16_t;

    struct PacketCaptureHeader
    {
        StreamId stream_identifier;
        std::uint32_t packet_length;

        static constexpr auto size()
        {
            // Hereinafter, in the absence of refelction (at least in C++23) we
            // enumerate the fields of the struct manually to calculate the size of
            // the struct.
            return sizeof(stream_identifier) + sizeof(packet_length);
        }
    };

    using PacketCaptureHeaderPtr = PacketCaptureHeader*;

    static_assert(6 == sizeof(PacketCaptureHeader), "PacketCaptureHeader size does not match the sum of its fields");
#pragma pack(pop)

    // clang-format off
/**
 * @brief System Event Message
 *
 * | Offset (bytes) | Size (bytes) | Type              | Description                                            | 
 * |----------------|--------------|-------------------|--------------------------------------------------------|
 * | 0              | 2            | Unsigned Integer  | OUCH Message Length (excluding this field) [expect 11] |
 * | 2              | 1            | Char              | OUCH Packet Type. Always ‘S’ indicating Sequenced      |
 * | 3              | 1            | Char              | OUCH Message Type. Always ‘S’ indicating System Event  |
 * | 4              | 8            | Unsigned Integer  | Time Stamp                                             |
 * | 12             | 1            | Char              | Event Enumeration                                      |
 */
// clang-format on
#pragma pack(push, 1)

    enum class PackeType : char
    {
        Sequenced = 'S'
    };

    enum class MessageType : char
    {
        SystemEvent = 'S', // 11
        Accepted = 'A',    // 66
        Replaced = 'U',    // 80
        Executed = 'E',    // 41
        Canceled = 'C'     // 29
    };

    struct OuchMessageHeader
    {
        std::uint16_t message_length;
        PackeType packet_type;
        MessageType message_type;
        std::uint64_t time_stamp;

        static constexpr auto size()
        {
            return sizeof(message_length) + sizeof(packet_type) + sizeof(message_type) + sizeof(time_stamp);
        }
    };

    using OuchMessageHeaderPtr = OuchMessageHeader*;

    struct OuchMessage : public OuchMessageHeader
    {
    };

    using OuchMessagePtr = OuchMessage*;
    using OuchMessages = std::vector<OuchMessagePtr>;

    struct SystemEventMessage : public OuchMessage
    {
        char event_enumeration;

        static constexpr auto size()
        {
            return OuchMessageHeader::size() + sizeof(event_enumeration);
        }
    };

#pragma pack(pop)

    static_assert(
        SystemEventMessage::size() == sizeof(SystemEventMessage),
        "SystemEventMessage size does not match the sum of its fields");
    static_assert(
        SystemEventMessage::size() == 11 + sizeof(OuchMessageHeader::message_length),
        "SystemEventMessage size does not match the specification size");

#pragma pack(push, 1)

    struct AcceptedMessage : public OuchMessage
    {
        char data[66 - OuchMessageHeader::size() + sizeof(OuchMessageHeader::message_length)];

        static constexpr auto size()
        {
            return OuchMessageHeader::size() + sizeof(data);
        }
    };

    static_assert(
        AcceptedMessage::size() == sizeof(AcceptedMessage),
        "AcceptedMessage size does not match the sum of its fields");
    static_assert(
        AcceptedMessage::size() == 66 + sizeof(OuchMessageHeader::message_length),
        "AcceptedMessage size does not match the specification size");

    struct ReplacedMessage : public OuchMessage
    {
        char data[80 - OuchMessageHeader::size() + sizeof(OuchMessageHeader::message_length)];

        static constexpr auto size()
        {
            return OuchMessageHeader::size() + sizeof(data);
        }
    };

    static_assert(
        ReplacedMessage::size() == sizeof(ReplacedMessage),
        "ReplacedMessage size does not match the sum of its fields");
    static_assert(
        ReplacedMessage::size() == 80 + sizeof(OuchMessageHeader::message_length),
        "ReplacedMessage size does not match the specification size");

    // clang-format off
    /**
     * @brief Executed Message
     *
     * | Offset (bytes) | Size (bytes) | Type              | Description                                            |
     * |----------------|--------------|-------------------|--------------------------------------------------------|
     * | 0              | 2            | Unsigned Integer  | OUCH Message Length (excluding this field) [expect 41] |
     * | 2              | 1            | Char              | OUCH Packet Type. Always ‘S’ indicating Sequenced      |
     * | 3              | 1            | Char              | OUCH Message Type. Always ‘E’ indicating Executed      |
     * | 4              | 8            | Unsigned Integer  | Time Stamp                                             |
     * | 12             | 14           | Text              | Order Token                                            |
     * | 26             | 4            | Unsigned Integer  | Executed Shares                                        |
     * | 30             | 4            | Unsigned Integer  | Executed Price (x 10,000)                              |
     * | 34             | 1            | Char              | Liquidity Flag                                         |
     * | 35             | 8            | Unsigned Integer  | Match Number                                           |
     */
    // clang-format on

    struct ExecutedMessage : public OuchMessage
    {
        std::array<char, 14> order_token;
        std::uint32_t executed_shares;
        std::uint32_t executed_price;
        char liquidity_flag;
        std::uint64_t match_number;

        static constexpr auto size()
        {
            return OuchMessageHeader::size() + sizeof(order_token) + sizeof(executed_shares) + sizeof(executed_price) +
                   sizeof(liquidity_flag) + sizeof(match_number);
        }
    };

    static_assert(
        ExecutedMessage::size() == sizeof(ExecutedMessage),
        "ExecutedMessage size does not match the sum of its fields");
    static_assert(
        ExecutedMessage::size() == 41 + sizeof(OuchMessageHeader::message_length),
        "ExecutedMessage size does not match the specification size");

    struct CanceledMessage : public OuchMessage
    {
        std::array<char, 29 - OuchMessageHeader::size() + sizeof(OuchMessageHeader::message_length)> data;

        static constexpr auto size()
        {
            return OuchMessageHeader::size() + sizeof(data);
        }
    };

    static_assert(
        CanceledMessage::size() == sizeof(CanceledMessage),
        "CanceledMessage size does not match the sum of its fields");
    static_assert(
        CanceledMessage::size() == 29 + sizeof(OuchMessageHeader::message_length),
        "CanceledMessage size does not match the specification size");
#pragma pack(pop)

    //using OuchMessage =
    //    std::variant<SystemEventMessage, AcceptedMessage, ReplacedMessage, ExecutedMessage, CanceledMessage>;
    //using OuchMessages = std::vector<OuchMessage>;

} // namespace Ouch