/**
 * @file OuchParser.h
 * @author Andriy Koval
 * @date 2025-02-07
 * 
 * @brief The main interface provided to parse OUCH dump and collect statistics
 * 
 * @copyright Copyright (c) 2025 Andriy Koval
 * 
 * This code is provided for evaluation purposes only as part of a technical assessment.
 */

#pragma once

#include <iosfwd>
#include <map>
#include <cstdint>
namespace Ouch
{
    struct StreamStats
    {
        std::uint64_t system_event_counter{0};
        std::uint64_t accepted_counter{0};
        std::uint64_t replaced_counter{0};
        std::uint64_t executed_counter{0};
        std::uint64_t canceled_counter{0};
        std::uint64_t executed_shares{0};
    };

    using StreamId = std::uint16_t; ///< TCP Stream Identifier

    /**
     * @brief The interface to read and parse OUCH dump, and collect statistics
     * 
     * @param stream - input stream to read OUCH packets from
     * @param read_buffer_size - block size in which data are read from @p stream
     * @return Collected message statistics, ordered by stream identifiers
     */
    std::map<StreamId, StreamStats> ProcessOuchPacketStream(std::istream& stream, std::size_t read_buffer_size);

} // namespace Ouch