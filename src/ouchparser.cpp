#include "ouchparser.h"

#include <bit>
#include <cassert>
#include <iostream>

namespace
{

    std::unordered_map<std::underlying_type_t<MessageType>, std::size_t> kMsgSize = {
        {std::to_underlying(MessageType::SystemEvent), 11},
        {std::to_underlying(MessageType::Accepted), 66},
        {std::to_underlying(MessageType::Replaced), 80},
        {std::to_underlying(MessageType::Executed), 41},
        {std::to_underlying(MessageType::Canceled), 29}};

    // Byteswap convert value from Big endian to native if needed
    template<std::integral T>
    constexpr T Byteswap(T value) noexcept
    {
        if constexpr (std::endian::native != std::endian::big)
        {
            return std::byteswap(value);
        }
        return value;
    }

    void Byteswap(PacketCaptureHeaderPtr packet_header)
    {
        packet_header->stream_identifier = Byteswap(packet_header->stream_identifier);
        packet_header->packet_length = Byteswap(packet_header->packet_length);
    }

    void Byteswap(OuchMessageHeaderPtr message_header)
    {
        message_header->message_length = Byteswap(message_header->message_length);
        message_header->time_stamp = Byteswap(message_header->time_stamp);
    }

    void ProcessMessage(const SystemEventMessage& message, StreamStats& stat)
    {
        stat.system_event_counter++;
        std::cout << "System event: " << stat.system_event_counter << std::endl;
    }
    void ProcessMessage(const AcceptedMessage& message, StreamStats& stat)
    {
        stat.accepted_counter++;
        std::cout << "Accepted Message: " << stat.accepted_counter << std::endl;
    }
    void ProcessMessage(const ReplacedMessage& message, StreamStats& stat)
    {
        stat.replaced_counter++;
        std::cout << "Replaced Message: " << stat.replaced_counter << std::endl;
    }
    void ProcessMessage(const ExecutedMessage& message, StreamStats& stat)
    {
        stat.executed_counter++;
        stat.executed_shares += Byteswap(message.executed_shares);
        std::cout << "Executed Message: " << stat.executed_counter << std::endl;
    }
    void ProcessMessage(const CanceledMessage& message, StreamStats& stat)
    {
        stat.canceled_counter++;
        std::cout << "Canceled Message: " << stat.canceled_counter << std::endl;
    }

} // namespace

std::map<StreamId, StreamStats> OuchParser::ProcessOuchPacketStream(std::istream& stream)
{
    // Read 1024 bytes at a time from the stream
    constexpr auto kBufferSize = 1024U;
    std::vector<std::byte> buffer(kBufferSize);
    auto bytes_to_read = buffer.size();
    std::size_t buffer_start_pos = 0;
    std::size_t cur_read_pos = 0;

    while (stream.read(reinterpret_cast<char*>(buffer.data() + buffer_start_pos), bytes_to_read))
    {
        std::cout << "=============== Read " << stream.gcount() << " bytes from stream at pos " << cur_read_pos << '('
                  << std::hex << cur_read_pos << std::dec << ')' << "======================\n";
        buffer.resize(buffer_start_pos + stream.gcount());

        std::span<std::byte> raw_memory_block(buffer.data(), buffer.size());
        std::span<std::byte> ouch_msg_memory_block;
        PacketCaptureHeaderPtr packet{nullptr};
        do
        {
            std::tie(packet, ouch_msg_memory_block, raw_memory_block) = ProcessMemoryBlock(raw_memory_block);
            if (packet != nullptr)
                ProcessStreamData(packet->stream_identifier, ouch_msg_memory_block);
        } while (packet != nullptr);

        // Move the remaining bytes to the beginning of the buffer
        std::copy(raw_memory_block.begin(), raw_memory_block.end(), buffer.begin());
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

std::tuple<PacketCaptureHeaderPtr, std::span<std::byte>, std::span<std::byte>> OuchParser::ProcessMemoryBlock(
    std::span<std::byte> memory_block)
{
    if (memory_block.size() < sizeof(PacketCaptureHeader))
    {
        return {nullptr, {}, memory_block};
    }

    PacketCaptureHeaderPtr pch = reinterpret_cast<PacketCaptureHeaderPtr>(memory_block.data());

    Byteswap(pch);

    auto packet_size = pch->packet_length + sizeof(PacketCaptureHeader);
    auto ouch_msg_size = pch->packet_length - sizeof(OuchMessageHeader::message_length);

    std::cout << "Stream: " << pch->stream_identifier << ", Packet length: " << pch->packet_length << '(' << std::hex
              << pch->packet_length << std::dec << ')' << ", Message length = " << ouch_msg_size << std::endl;

    if (packet_size > memory_block.size())
    {
        Byteswap(pch); // swap it back as we'll return here to read the
                       // complete packet content

        std::cout << "Packet length: " << packet_size << " is greater than memory block " << memory_block.size()
                  << std::endl;
        return {nullptr, {}, memory_block};
    }

    std::span<std::byte> ouch_msg_memory_block(memory_block.data() + sizeof(PacketCaptureHeader), pch->packet_length);
    std::span<std::byte> remaining_memory_block(memory_block.data() + packet_size, memory_block.size() - packet_size);

    return {pch, ouch_msg_memory_block, remaining_memory_block};
}

bool OuchParser::ProcessStreamData(StreamId stream_id, std::span<std::byte> ouch_message_data)
{
    auto ouch_message = ouch_message_data;
    auto& partial_message = message_cache_[stream_id];
    std::vector<std::byte> complete_message;
    OuchMessageHeaderPtr ouch_message_hdr{nullptr};

    if (!partial_message.empty())
    {
        auto partial_message_size = partial_message.size();
        // Add ouch_message_data to partial_message
        complete_message = std::move(partial_message);

        complete_message.insert(complete_message.end(), ouch_message_data.begin(), ouch_message_data.end());

        std::cout << "Assembling OUCH message parts: " << partial_message_size << '+' << ouch_message_data.size() << '='
                  << complete_message.size() << '\n';
        ouch_message_hdr = reinterpret_cast<OuchMessageHeaderPtr>(complete_message.data());

        const auto msgSize = kMsgSize[std::to_underlying(ouch_message_hdr->message_type)];

        if (complete_message.size() != msgSize + sizeof(OuchMessageHeader::message_length))
        {
            std::cerr << "ERROR: Assembled size " << complete_message.size() << " does not match type size " << msgSize
                      << "\n";
            return false;
        }
    }
    else
    {
        ouch_message_hdr = reinterpret_cast<OuchMessageHeaderPtr>(ouch_message_data.data());

        bool is_partial_message =
            (ouch_message_data.size() < sizeof(OuchMessageHeader)) ||
            (ouch_message_data.size() <
             kMsgSize[std::to_underlying(ouch_message_hdr->message_type)] + sizeof(OuchMessageHeader::message_length));

        std::cout << "DBG: Data size " << ouch_message_data.size() << "\n";

        if (is_partial_message)
        {
            std::cout << "Partial OUCH message found. Saving partial data for stream " << stream_id << ", message type "
                      << (int)std::to_underlying(ouch_message_hdr->message_type) << "\n";

            partial_message.insert(partial_message.end(), ouch_message_data.begin(), ouch_message_data.end());

            return true;
        }
    }

    Byteswap(ouch_message_hdr);

    StreamStats& stat = stream_stat_[stream_id];

    switch (ouch_message_hdr->message_type)
    {
        case MessageType::SystemEvent:
            ProcessMessage(*reinterpret_cast<SystemEventMessage*>(ouch_message_hdr), stat);
            break;
        case MessageType::Accepted:
            ProcessMessage(*reinterpret_cast<AcceptedMessage*>(ouch_message_hdr), stat);
            break;
        case MessageType::Replaced:
            ProcessMessage(*reinterpret_cast<ReplacedMessage*>(ouch_message_hdr), stat);
            break;
        case MessageType::Executed:
            ProcessMessage(*reinterpret_cast<ExecutedMessage*>(ouch_message_hdr), stat);
            break;
        case MessageType::Canceled:
            ProcessMessage(*reinterpret_cast<CanceledMessage*>(ouch_message_hdr), stat);
            break;
        default:
            // assert(false);
            std::cerr << "ERROR: Unknown message type!\n";
    }

    return true;
}
