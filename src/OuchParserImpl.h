/**
 * @file OuchParserImpl.h
 * @author Andriy Koval
 * @date 2025-02-07
 * 
 * @brief OuchParser helper class that implement OUCH dump parsing, partial record assembling and statistics collection
 * 
 * @copyright Copyright (c) 2025 Andriy Koval
 * 
 * This code is provided for evaluation purposes only as part of a technical assessment.
 */

#pragma once

#include <OuchParser/OuchParser.h>

#include "OuchProtocol.h"

#include <span>
#include <vector>
#include <unordered_map>
#include <optional>

namespace Ouch
{
    /**
      * @brief OuchParser helper class implements OUCH dump parsing, partial record assembling and statistics collection
      */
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
            std::tuple<std::optional<StreamId>, OuchParser::OuchMessageMemoryBlock, OuchParser::MemoryBlock>;

        /**
          * @brief Parse one packet at a time from a memory block. 
          * 
          * @param memory_block The raw memory block
          * @return 1) Pointer to the packet header (nullptr if end of memory block is reached)
          * @return 2) Raw memory block containing the OUCH message (full or partial)
          * @return 3) The remaining raw memory block to parse on the next iteration
          */
        ProcessMemoryBlockOutcome ProcessMemoryBlock(MemoryBlock memory_block) const;

        /**
          * @brief Handles message data (full or partial). 
          * Remembers partial messages data or merges it with the previsouly saved partial data.
          * 
          * @param stream_id Stream identifier from the packet header
          * @param ouch_message_data Raw memory block provided by @ref ProcessMemoryBlock
          * @return true if the data are handled succesfully
          * @return false if error occured during data processing, the data are ignored
          */
        bool ProcessStreamData(StreamId stream_id, OuchMessageMemoryBlock ouch_message_data);

        /**
          * @brief Proceess full OUCH message and collects statistics
          * 
          * @param message Full OUCH message
          * @return true if the message is handled succesfully, false - otherwise
          */
        bool ProcessOuchPacket(OuchMessagePtr message);

        /**
          * @brief Message cache is requred to store partial message data for a particular stream.
          */
        std::unordered_map<StreamId, PartialMessage> message_cache_;

        /**
          * @brief Stream statistics to collect and return upon completion as result of @ref ProcessOuchPacketStream
          */
        std::unordered_map<StreamId, StreamStats> stream_stat_;
    };
} // namespace Ouch