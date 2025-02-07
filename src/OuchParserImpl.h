/**
 * @file OuchParserImpl.h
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

#include "OuchParser/OuchParser.h"

#include "OuchProtocol.h"

namespace Ouch
{
    // 'S' System Event Message
    // 'A' Accepted Message
    // 'R' Replaced Message
    // 'E' Executed Message
    // 'C' Canceled Message

    // Thread 1: Reader() => MemBlock => Parser(MemBlock) + convert BigEndian ->
    // PlatformEndian => vector<OuchPacket*>

    /// @brief Parses a raw memory block containing OuchPackets
    /// @param memory_block Raw memory block containing OuchPackets
    /// @return Array of OuchPackets and the remaining memory block
    //std::pair<OuchPackets, std::span<std::byte>> ParseMemoryBlock(std::span<std::byte> memory_block);

    // Thread 2: Parser(vector<OuchPacket*>)
    // => splitPacketsByStream() => map<streamId, vector<OuchPacket*>>
    //std::unordered_map<StreamId, OuchPackets> SplitOuchPacketsByStream(OuchPackets&& ouch_packets);

    // Thread 3:
    // Handler({streamId, vector<OuchPacket>}) => reassemblePackets(ouchPackets) =>
    // vector<OuchMessage*> => processMessages(ouchMessages) => stats
    // OuchMessages ReassembleOuchPackets(OuchPackets&& ouch_packets);

    // Another approach - instantly handle packet-by-packet
    // std::pair<OuchPacketPtr, std::span<std::byte>> GetNextPacket(std::span<std::byte> memory_block);

    //OuchMessage PacketToMessage(OuchPacketPtr packet);

    class OuchParser
    {
    public:
        OuchParser() = default;
        std::map<StreamId, StreamStats> ProcessOuchPacketStream(
            std::istream& stream, std::size_t read_buffer_size = 4096);

        using MemoryBlock = std::span<std::byte>;

    private:
        using PartialMessage = std::vector<std::byte>;
        using OuchMessageMemoryBlock = MemoryBlock;
        using ProcessMemoryBlockOutcome =
            std::tuple<PacketCaptureHeaderPtr, OuchParser::OuchMessageMemoryBlock, OuchParser::MemoryBlock>;

        ProcessMemoryBlockOutcome ProcessMemoryBlock(MemoryBlock memory_block) const;
        bool ProcessStreamData(StreamId stream_id, OuchMessageMemoryBlock ouch_message_data);
        bool ProcessOuchPacket(OuchMessagePtr message);

        std::unordered_map<StreamId, PartialMessage> message_cache_;
        std::unordered_map<StreamId, StreamStats> stream_stat_;
    };

    // https://github.com/boundary/wireshark/blob/master/epan/dissectors/packet-ouch.c#L705

    // vector<StatMessageHandlers> mh;
    // mh['S'] = SystemEventMessageHandler;
    // mh['A'] = AcceptedMessageHandler;
    // mh['Z'] = DefaultMessageHandler; // noop

    // Put all message handlers in a file
    // SystemEventMessageHandler(OuchMessage* msg)
    // {
    //    auto &stat = stats[msg->stream_id];
    //    stat.system_event_counter++;
    //}
    // ....
} // namespace Ouch