/**
 * @file OuchParserBenchmark.cpp
 * @author Andriy Koval
 * @date 2025-02-07
 * 
 * @brief Solution for the given test task.
 * 
 * @copyright Copyright (c) 2025 Andriy Koval
 * 
 * This code is provided for evaluation purposes only as part of a technical assessment.
 */

#include <OuchParser/OuchParser.h>

#include <benchmark/benchmark.h>

#include <fstream>
#include <stdexcept>

static void BM_OuchParser(benchmark::State& state)
{
    auto read_buffer_size = state.range(0);

    const std::string kOuchFileName{"OUCHLMM2.incoming.packets"};
    for (auto _ : state)
    {
        state.PauseTiming();
        std::ifstream file(kOuchFileName, std::ios::binary);
        if (!file)
        {
            throw std::runtime_error("Failed to open OUCH packets dump file " + kOuchFileName);
        }
        state.ResumeTiming();

        Ouch::ProcessOuchPacketStream(file, read_buffer_size);
    }
}

// Benchmark the different size of read buffers
BENCHMARK(BM_OuchParser)->RangeMultiplier(4)->Range(1024, 16 * 1024 * 1024)->Unit(benchmark::kMillisecond);

BENCHMARK_MAIN();