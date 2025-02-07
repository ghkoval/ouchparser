/**
 * @file OuchParser.cpp
 * @author Andriy Koval
 * @date 2025-02-07
 * 
 * @brief The public interface implementation
 * 
 * @copyright Copyright (c) 2025 Andriy Koval
 * 
 * This code is provided for evaluation purposes only as part of a technical assessment.
 */

#include <OuchParser/OuchParser.h>
#include "OuchParserImpl.h"

namespace Ouch
{
    std::map<StreamId, StreamStats> ProcessOuchPacketStream(std::istream& is, std::size_t read_buffer_size)
    {
        return OuchParser().ProcessOuchPacketStream(is, read_buffer_size);
    }
}