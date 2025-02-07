#pragma once

#include <iosfwd>
#include <map>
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

    using StreamId = std::uint16_t;

    std::map<StreamId, StreamStats> ProcessOuchPacketStream(std::istream& stream, std::size_t read_buffer_size);

} // namespace Ouch