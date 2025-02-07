/**
 * @file OuchParserImpl.cpp
 * @author Andriy Koval
 * @date 2025-02-07
 * 
 * @brief Solution for the given test task.
 * 
 * @copyright Copyright (c) 2025 Andriy Koval
 * 
 * This code is provided for evaluation purposes only as part of a technical assessment.
 */

#include "OuchParserImpl.h"
#include "OuchByteSwap.h"

#include <OuchParser/OuchParser.h>
#include <OuchParser/OuchTimer.h>

#include <bit>
#include <cassert>
#include <iostream>
#include <utility>

using namespace Ouch;

namespace
{

    template<typename T, typename MemoryBlockT>
    T* MemoryBlockCast(MemoryBlockT& memory_block)
    {
        return reinterpret_cast<T*>(memory_block.data());
    }

    auto GetMessageSize(MessageType type)
    {
        using enum Ouch::MessageType;

        // Message type is char, i.e the max value would 255.
        // We use only small subset of that range, however if should be slightly faster than
        // unordered_map, as it is a real O(1) and more cache friendly.
        // Given that the function is used very frequently its performance matters.
        using MessageUnderlyingType = std::underlying_type_t<MessageType>;
        using MessageTypes = std::array<MessageUnderlyingType, std::numeric_limits<MessageUnderlyingType>::max()>;

        struct MessageTypesHolder
        {
            MessageTypesHolder()
            {
                message_types[std::to_underlying(SystemEvent)] = 11;
                message_types[std::to_underlying(Accepted)] = 66;
                message_types[std::to_underlying(Replaced)] = 80;
                message_types[std::to_underlying(Executed)] = 41;
                message_types[std::to_underlying(Canceled)] = 29;
            }

            MessageTypes message_types;
        };
        static MessageTypesHolder holder;

        assert(std::to_underlying(type) >= 0);

        return holder.message_types[std::to_underlying(type)];
    }

    auto GetMessageSizeUsingHashMap(MessageType type) ///< not used, see optimized version above
    {
        using enum Ouch::MessageType;
        static std::unordered_map<std::underlying_type_t<MessageType>, std::size_t> kMsgSize = {
            {std::to_underlying(SystemEvent), 11},
            {std::to_underlying(Accepted), 66},
            {std::to_underlying(Replaced), 80},
            {std::to_underlying(Executed), 41},
            {std::to_underlying(Canceled), 29}};

        return kMsgSize[std::to_underlying(type)];
    }

    void Byteswap(PacketCaptureHeaderPtr packet_header)
    {
        Ouch::Byteswap(packet_header->stream_identifier);
        Ouch::Byteswap(packet_header->packet_length);
    }

    void Byteswap(OuchMessageHeaderPtr message_header)
    {
        Ouch::Byteswap(message_header->message_length);
        Ouch::Byteswap(message_header->time_stamp);
    }

    inline void ProcessMessage(const SystemEventMessage&, StreamStats& stat)
    {
        stat.system_event_counter++;
    }
    inline void ProcessMessage(const AcceptedMessage&, StreamStats& stat)
    {
        stat.accepted_counter++;
    }
    inline void ProcessMessage(const ReplacedMessage&, StreamStats& stat)
    {
        stat.replaced_counter++;
    }
    inline void ProcessMessage(const ExecutedMessage& message, StreamStats& stat)
    {
        stat.executed_counter++;
        auto executed_shares = message.executed_shares;
        stat.executed_shares += Ouch::Byteswap(executed_shares);
    }
    inline void ProcessMessage(const CanceledMessage&, StreamStats& stat)
    {
        stat.canceled_counter++;
    }

    bool ProcessOuchMessage(OuchMessagePtr message, StreamStats& stat)
    {
        switch (message->message_type)
        {
            using enum MessageType;
            case SystemEvent:
                ProcessMessage(*static_cast<SystemEventMessage*>(message), stat);
                break;
            case Accepted:
                ProcessMessage(*static_cast<AcceptedMessage*>(message), stat);
                break;
            case Replaced:
                ProcessMessage(*static_cast<ReplacedMessage*>(message), stat);
                break;
            case Executed:
                ProcessMessage(*static_cast<ExecutedMessage*>(message), stat);
                break;
            case Canceled:
                ProcessMessage(*static_cast<CanceledMessage*>(message), stat);
                break;
            default:
                std::cerr << "ERROR: Unknown message type!" << std::endl;
                return false;
        }

        return true;
    }

} // namespace

OuchParser::ProcessMemoryBlockOutcome OuchParser::ProcessMemoryBlock(MemoryBlock memory_block) const
{
    if (memory_block.size() < sizeof(PacketCaptureHeader))
    {
        return {nullptr, {}, memory_block};
    }

    auto packet_header = MemoryBlockCast<PacketCaptureHeader>(memory_block);
    Byteswap(packet_header);

    const auto packet_size = packet_header->packet_length + sizeof(PacketCaptureHeader);
    if (packet_size > memory_block.size())
    {
        Byteswap(packet_header); // swap it back as we'll return here to read the complete packet content
        return {nullptr, {}, memory_block};
    }

    MemoryBlock ouch_msg_memory_block(memory_block.data() + sizeof(PacketCaptureHeader), packet_header->packet_length);
    MemoryBlock remaining_memory_block(memory_block.data() + packet_size, memory_block.size() - packet_size);

    return {packet_header, ouch_msg_memory_block, remaining_memory_block};
}

bool OuchParser::ProcessStreamData(StreamId stream_id, OuchMessageMemoryBlock ouch_message_data)
{
    auto& partial_message = message_cache_[stream_id];
    std::optional<std::vector<std::byte>> complete_message;
    OuchMessageHeaderPtr ouch_message_hdr{nullptr};

    // "Each packet either contains the full OUCH protocol message or a partial OUCH protocol message
    //  that is completed by a subsequent packet that belongs to the same stream."
    // The current implementation understands that specification statement that each message can be
    // split to max 2 parts, and those parts go one after another for a given stream packets.

    if (partial_message.empty())
    {
        // No partial data were previosuly saved for the stream. Check if the current is partial.

        ouch_message_hdr = MemoryBlockCast<OuchMessageHeader>(ouch_message_data);

        const bool is_partial_message = (ouch_message_data.size() < sizeof(OuchMessageHeader)) ||
                                        (ouch_message_data.size() < GetMessageSize(ouch_message_hdr->message_type) +
                                                                        sizeof(OuchMessageHeader::message_length));
        if (is_partial_message)
        {
            // Partial OUCH message found. Save partial data for processing on the next iteration
            partial_message.insert(partial_message.end(), ouch_message_data.begin(), ouch_message_data.end());
            return true;
        }
    }
    else
    {
        // There is a partial message available, let's assemble it with the current packet data

        complete_message = std::move(partial_message);
        complete_message->insert(complete_message->end(), ouch_message_data.begin(), ouch_message_data.end());

        ouch_message_hdr = MemoryBlockCast<OuchMessageHeader>(*complete_message);

        const auto msgSize = GetMessageSize(ouch_message_hdr->message_type);
        if (complete_message->size() != msgSize + sizeof(OuchMessageHeader::message_length))
        {
            // This is an error, as assembled size does not match type size
            return false;
        }
    }

    Byteswap(ouch_message_hdr);
    return ProcessOuchMessage(static_cast<OuchMessagePtr>(ouch_message_hdr), stream_stat_[stream_id]);
}

std::map<StreamId, StreamStats> OuchParser::ProcessOuchPacketStream(std::istream& stream, std::size_t read_buffer_size)
{
    // Timer timer("OuchParser::ProcessOuchPacketStream");

    std::vector<std::byte> buffer(read_buffer_size);
    auto bytes_to_read = buffer.size();
    std::streamsize buffer_start_pos = 0;
    std::streamsize cur_read_pos = 0;

    while (!stream.eof())
    {
        stream.read(reinterpret_cast<char*>(buffer.data() + buffer_start_pos), bytes_to_read);
        buffer.resize(buffer_start_pos + stream.gcount()); // resize to actual amount of bytes read

        MemoryBlock raw_memory_block(buffer.data(), buffer.size());
        OuchMessageMemoryBlock ouch_msg_memory_block;
        PacketCaptureHeaderPtr packet{nullptr};
        do
        {
            std::tie(packet, ouch_msg_memory_block, raw_memory_block) = ProcessMemoryBlock(raw_memory_block);
            if (packet != nullptr)
            {
                ProcessStreamData(packet->stream_identifier, ouch_msg_memory_block);
            }
        } while (packet != nullptr);

        // Move the remaining bytes to the beginning of the buffer
        std::ranges::copy(raw_memory_block, buffer.begin());
        buffer_start_pos = raw_memory_block.size();

        cur_read_pos += bytes_to_read;
        bytes_to_read = buffer.size() - buffer_start_pos;
    }

    // Let's order the results by stream_id before returning
    std::map<StreamId, StreamStats> result;
    for (const auto& [stream_id, stream_stat] : stream_stat_)
    {
        result[stream_id] = stream_stat;
    }

    return result;
}