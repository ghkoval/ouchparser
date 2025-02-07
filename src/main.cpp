#include <fstream>
#include <iostream>

#include "ouchparser.h"

int main() {
    constexpr auto kOuchFileName = "OUCHLMM2.incoming.packets";
    std::ifstream file(kOuchFileName, std::ios::binary);
    if (!file) {
        std::cerr << "Failed to open OUCH packets dump file " << kOuchFileName
                  << std::endl;
        return 1;
    }

    OuchParser parser;
    StreamStats total_stats{};
    auto stream_stats = parser.ProcessOuchPacketStream(file);
    for (const auto& [stream_id, stats] : stream_stats) {
        std::cout << "Stream " << stream_id << std::endl;

        std::cout << "  Accepted: " << stats.accepted_counter << " messages"
                  << std::endl;
        total_stats.accepted_counter += stats.accepted_counter;

        std::cout << "  System Event: " << stats.system_event_counter
                  << "messages" << std::endl;
        total_stats.system_event_counter += stats.system_event_counter;

        std::cout << "  Replaced: " << stats.replaced_counter << " messages"
                  << std::endl;
        total_stats.replaced_counter += stats.replaced_counter;

        std::cout << "  Canceled: " << stats.canceled_counter << " messages"
                  << std::endl;
        total_stats.canceled_counter += stats.canceled_counter;

        std::cout << "  Executed: " << stats.executed_counter
                  << " messages: " << stats.executed_shares
                  << " executed shares" << std::endl;
        total_stats.executed_counter += stats.executed_counter;
        total_stats.executed_shares += stats.executed_shares;

        std::cout << std::endl;
    }

    std::cout << "Totals:" << std::endl;
    std::cout << "  Accepted: " << total_stats.accepted_counter << " messages"
              << std::endl;

    std::cout << "  System Event: " << total_stats.system_event_counter
              << "messages" << std::endl;

    std::cout << "  Replaced: " << total_stats.replaced_counter << " messages"
              << std::endl;

    std::cout << "  Canceled: " << total_stats.canceled_counter << " messages"
              << std::endl;

    std::cout << "  Executed: " << total_stats.executed_counter
              << " messages: " << total_stats.executed_shares
              << " executed shares" << std::endl;

    return 0;
}