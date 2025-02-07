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
#include <cstring>
#include <tuple>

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
    [[nodiscard]] constexpr T SafeByteswap(const void* value) noexcept
    {
        T aligned_value{0};
        std::memcpy(&aligned_value, value, sizeof(T));

        if constexpr (std::endian::native != std::endian::big)
        {
            return std::byteswap(aligned_value);
        }

        return aligned_value;
    }

    template<std::integral T>
    constexpr void SafeByteswapInplace(void* value) noexcept
    {
        if constexpr (std::endian::native != std::endian::big)
        {
            T aligned_value{0};
            std::memcpy(&aligned_value, value, sizeof(T));

            auto swapped_value = std::byteswap(aligned_value);
            std::memcpy(value, &swapped_value, sizeof(T));
        }
    }
} // namespace Ouch