/**
 * @file main.cpp
 * @author Andriy Koval
 * @date 2025-02-07
 * 
 * @brief Solution for the given test task.
 * 
 * @copyright Copyright (c) 2025 Andriy Koval
 * 
 * This code is provided for evaluation purposes only as part of a technical assessment.
 */

#include <fstream>
#include <iostream>

#include <OuchParser/OuchParser.h>
#include <OuchParser/OuchTimer.h>

namespace
{
    void PrintStatistics(const Ouch::StreamStats& stats)
    {
        std::cout << "  Accepted: " << stats.accepted_counter << " messages" << std::endl;
        std::cout << "  System Event: " << stats.system_event_counter << " messages" << std::endl;
        std::cout << "  Replaced: " << stats.replaced_counter << " messages" << std::endl;
        std::cout << "  Canceled: " << stats.canceled_counter << " messages" << std::endl;
        std::cout << "  Executed: " << stats.executed_counter << " messages: " << stats.executed_shares
                  << " executed shares" << std::endl;
        std::cout << std::endl;
    }
}

int main(int argc, char* argv[])
{
    Ouch::Timer timer("main");

    try
    {
        const auto kOuchFileName = (argc < 2) ? "OUCHLMM2.incoming.packets" : argv[1];
        std::ifstream file(kOuchFileName, std::ios::binary);
        if (!file)
        {
            std::cerr << "Failed to open OUCH packets dump file " << kOuchFileName << std::endl;
            return 1;
        }
        else
        {
            std::cout << "Parsing OUCH packets dump file " << kOuchFileName << std::endl;
        }

        Ouch::StreamStats total_stats{};
        for (const auto& [stream_id, stream_stats] : Ouch::ProcessOuchPacketStream(file, 8 * 1024))
        {
            std::cout << "Stream " << stream_id << std::endl;
            PrintStatistics(stream_stats);

            total_stats.accepted_counter += stream_stats.accepted_counter;
            total_stats.system_event_counter += stream_stats.system_event_counter;
            total_stats.replaced_counter += stream_stats.replaced_counter;
            total_stats.canceled_counter += stream_stats.canceled_counter;
            total_stats.executed_counter += stream_stats.executed_counter;
            total_stats.executed_shares += stream_stats.executed_shares;
        }

        std::cout << "Totals:" << std::endl;
        PrintStatistics(total_stats);
    }
    catch (const std::exception& e)
    {
        std::cerr << "Exception caught: " << e.what() << '\n';
        return 2;
    }

    return 0;
}