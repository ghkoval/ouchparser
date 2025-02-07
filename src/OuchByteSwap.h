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

    inline void Byteswap(PacketCaptureHeaderPtr packet_header)
    {
        Byteswap(packet_header->stream_identifier);
        Byteswap(packet_header->packet_length);
    }

    inline void Byteswap(OuchMessageHeaderPtr message_header)
    {
        Byteswap(message_header->message_length);
        Byteswap(message_header->time_stamp);
    }
} // namespace Ouch