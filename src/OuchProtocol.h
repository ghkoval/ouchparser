/**
 * @file OuchProtocol.h
 * @author Andriy Koval
 * @date 2025-02-07
 * 
 * @brief Solution for the given test task.
 * 
 * @copyright Copyright (c) 2025 Andriy Koval
 * 
 * This code is provided for evaluation purposes only as part of a technical assessment.
 */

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
    using StreamId = std::uint16_t; ///< TCP Stream Identifier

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

/**
     * @brief Packet Capture Header
     *
     * | Offset (bytes) | Size (bytes) | Type              | Description        |
     * |----------------|--------------|-------------------|--------------------|
     * | 0              | 2            | Unsigned Integer  | Stream Identifier  |
     * | 2              | 4            | Unsigned Integer  | Packet Length      |
     */
#pragma pack(push, 2)
    struct PacketCaptureHeader
    {
        StreamId stream_identifier;
        std::uint32_t packet_length;
    };

    using PacketCaptureHeaderPtr = PacketCaptureHeader*;

    static_assert(6 == sizeof(PacketCaptureHeader), "PacketCaptureHeader size does not match the specification size");
#pragma pack(pop)

#pragma pack(push, 1)
    /**
     * @brief OUCH Message Header - the common part for all OUCH messages
     *
     * | Offset (bytes) | Size (bytes) | Type              | Description                                            |
     * |----------------|--------------|-------------------|--------------------------------------------------------|
     * | 0              | 2            | Unsigned Integer  | OUCH Message Length (excluding this field)             |
     * | 2              | 1            | Char              | OUCH Packet Type. Always ‘S’ indicating Sequenced      |
     * | 3              | 1            | Char              | OUCH Message Type. Always ‘S’ indicating System Event  |
     * | 4              | 8            | Unsigned Integer  | Time Stamp                                             |
     */
    struct OuchMessageHeader
    {
        std::uint16_t message_length; ///< OUCH Message Length (excluding this field)
        PackeType packet_type;        ///< OUCH Packet Type. Always ‘S’ indicating Sequenced
        MessageType message_type;     ///< OUCH Message Type. Always ‘S’ indicating System Event
        std::uint64_t time_stamp;
    };
    static_assert(12 == sizeof(OuchMessageHeader), "OuchMessageHeader size does not match the specification size");

    using OuchMessageHeaderPtr = OuchMessageHeader*;

    struct OuchMessage : public OuchMessageHeader
    {
    };
    using OuchMessagePtr = OuchMessage*;

    /**
    * @brief Helper funciton to calculate size of the OUCH message according to specification (excluding the Message Length)
    * @tparam OuchMessageT OUCH protocol message type
    * @return Size of the message excluding the Message Length
    */
    template<typename OuchMessageT>
    constexpr auto Size()
    {
        return sizeof(OuchMessageT) - sizeof(OuchMessageHeader::message_length);
    }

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
    struct SystemEventMessage : public OuchMessage
    {
        char event_enumeration;
    };

    static_assert(Size<SystemEventMessage>() == 11, "SystemEventMessage size does not match the specification size");

    /**
    * @brief Accepted Message.
    * 
    * | Offset (bytes) | Size (bytes) | Type             | Description                                      |
    * |----------------|--------------|------------------|--------------------------------------------------|
    * | 0              | 2            | Unsigned Integer | OUCH Message Length (excluding this field) [expect 66] |
    * | 2              | 1            | Char             | OUCH Packet Type. Always ‘S’ indicating Sequenced |
    * | 3              | 1            | Char             | OUCH Message Type. Always ‘A’ indicating Accepted |
    * | 4              | 8            | Unsigned Integer | Time Stamp                                       |
    * | 12             | 14           | Text             | Order Token                                      |
    * | 26             | 1            | Char             | Side                                             |
    * | 27             | 4            | Unsigned Integer | Shares                                           |
    * | 31             | 8            | Text             | Symbol                                           |
    * | 39             | 4            | Unsigned Integer | Price (x 10,000)                                 |
    * | 43             | 4            | Unsigned Integer | Time In Force                                    |
    * | 47             | 4            | Text             | Firm                                             |
    * | 51             | 1            | Char             | Display                                          |
    * | 52             | 8            | Unsigned Integer | Order Reference Number                           |
    * | 60             | 1            | Char             | Order Capacity                                   |
    * | 61             | 1            | Char             | Intermarket Sweep                                |
    * | 62             | 4            | Unsigned Integer | Minimum Quantity                                 |
    * | 66             | 1            | Char             | Cross Type                                       |
    * | 67             | 1            | Char             | Order State                                      |
    */
    struct AcceptedMessage : public OuchMessage
    {
        // Message speicifc fields to be added when needed.
        // They are not required to count the messages.
        std::array<char, 66 - sizeof(OuchMessageHeader) + sizeof(OuchMessageHeader::message_length)> data;
    };

    static_assert(Size<AcceptedMessage>() == 66, "AcceptedMessage size does not match the specification size");

    /**
    * @brief Replaced Message
    * 
    * | Offset (bytes) | Size (bytes) | Type              | Description                                      |
    * |----------------|--------------|-------------------|--------------------------------------------------|
    * | 0              | 2            | Unsigned Integer  | OUCH Message Length (excluding this field) [expect 80] |
    * | 2              | 1            | Char              | OUCH Packet Type. Always ‘S’ indicating Sequenced |
    * | 3              | 1            | Char              | OUCH Message Type. Always ‘U’ indicating Replaced |
    * | 4              | 8            | Unsigned Integer  | Time Stamp                                        |
    * | 12             | 14           | Text              | Order Token                                       |
    * | 26             | 1            | Char              | Side                                              |
    * | 27             | 4            | Unsigned Integer  | Shares                                            |
    * | 31             | 8            | Text              | Symbol                                            |
    * | 39             | 4            | Unsigned Integer  | Price (x 10,000)                                  |
    * | 43             | 4            | Unsigned Integer  | Time In Force                                     |
    * | 47             | 4            | Text              | Firm                                              |
    * | 51             | 1            | Char              | Display                                           |
    * | 52             | 8            | Unsigned Integer  | Order Reference Number                            |
    * | 60             | 1            | Char              | Order Capacity                                    |
    * | 61             | 1            | Char              | Intermarket Sweep                                 |
    * | 62             | 4            | Unsigned Integer  | Minimum Quantity                                  |
    * | 66             | 1            | Char              | Cross Type                                        |
    * | 67             | 1            | Char              | Order State                                       |
    * | 68             | 14           | Text              | Previous Order Token                              |
    */
    struct ReplacedMessage : public OuchMessage
    {
        // Message speicifc fields to be added when needed.
        // They are not required to count the messages.
        std::array<char, 80 - sizeof(OuchMessageHeader) + sizeof(OuchMessageHeader::message_length)> data;
    };

    static_assert(Size<ReplacedMessage>() == 80, "AcceptedMessage size does not match the specification size");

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
    struct ExecutedMessage : public OuchMessage
    {
        std::array<char, 14> order_token;
        std::uint32_t executed_shares;
        std::uint32_t executed_price;
        char liquidity_flag;
        std::uint64_t match_number;
    };

    static_assert(Size<ExecutedMessage>() == 41, "AcceptedMessage size does not match the specification size");

    /**
    * @brief Canceled Message
    *
    * | Offset (bytes) | Size (bytes) | Type             | Description                                              |
    * |----------------|--------------|------------------|----------------------------------------------------------|
    * | 0              | 2            | Unsigned Integer | OUCH Message Length (excluding this field) [expect 29]   |
    * | 2              | 1            | Char             | OUCH Packet Type. Always ‘S’ indicating Sequenced        |
    * | 3              | 1            | Char             | OUCH Message Type. Always ‘C’ indicating Canceled        |
    * | 4              | 8            | Unsigned Integer | Time Stamp                                               |
    * | 12             | 14           | Text             | Order Token                                              |
    * | 26             | 4            | Unsigned Integer | Decrement Shares                                         |
    * | 30             | 1            | Char             | Reason                                                   |
    */
    struct CanceledMessage : public OuchMessage
    {
        // Message speicifc fields to be added when needed.
        // They are not required to count the messages.
        std::array<char, 29 - sizeof(OuchMessageHeader) + sizeof(OuchMessageHeader::message_length)> data;
    };

    static_assert(Size<CanceledMessage>() == 29, "CanceledMessage size does not match the specification size");

#pragma pack(pop)

} // namespace Ouch