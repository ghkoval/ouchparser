#include "OuchParser.h"
#include "OuchParserImpl.h"

namespace Ouch
{
    std::map<StreamId, StreamStats> ProcessOuchPacketStream(std::istream& is, std::size_t read_buffer_size)
    {
        return OuchParser().ProcessOuchPacketStream(is, read_buffer_size);
    }
}