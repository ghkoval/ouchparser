/**
 * @file OuchByteSwap.h
 * @author Andriy Koval
 * @date 2025-02-07
 * 
 * @brief Utility functions to support endiannes conversions
 * 
 * @copyright Copyright (c) 2025 Andriy Koval
 * 
 * This code is provided for evaluation purposes only as part of a technical assessment.
 */

#pragma once

#include "OuchProtocol.h"

#include <bit>
#include <concepts>

namespace Ouch
{
    // Byteswap convert value from Big endian to native if needed
    template<std::integral T>
    constexpr T Byteswap(T& value) noexcept
    {
        if constexpr (std::endian::native != std::endian::big)
        {
            value = std::byteswap(value);
        }
        return value;
    }

    // SafeByteswap handles correclty the misaligned addresses
    template<std::integral T>
    constexpr void SafeByteswap(void* value) noexcept
    {
        if constexpr (std::endian::native != std::endian::big)
        {
            T alignedValue{0};
            std::memcpy(&alignedValue, value, sizeof(T));
            auto swappedValue = std::byteswap(alignedValue);
            std::memcpy(&value, &swappedValue, sizeof(T));
        }
    }

    template<std::integral T>
    constexpr T SafeByteswap(const void* value) noexcept
    {
        T alignedValue{0};
        std::memcpy(&alignedValue, value, sizeof(T));

        if constexpr (std::endian::native != std::endian::big)
        {
            return std::byteswap(alignedValue);
        }

        return alignedValue;
    }

    inline void Byteswap(PacketCaptureHeaderPtr packet_header)
    {
        SafeByteswap<std::uint16_t>(&(packet_header->stream_identifier));
        SafeByteswap<std::uint32_t>(&(packet_header->packet_length));
    }

    inline void Byteswap(OuchMessageHeaderPtr message_header)
    {
        SafeByteswap<std::uint16_t>(&(message_header->message_length));
        SafeByteswap<std::uint64_t>(&(message_header->time_stamp));
    }
} // namespace Ouch