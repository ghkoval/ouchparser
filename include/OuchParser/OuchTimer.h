/**
 * @file OuchTimer.h
 * @author Andriy Koval
 * @date 2025-02-07
 * 
 * @brief Solution for the given test task.
 * 
 * @copyright Copyright (c) 2025 Andriy Koval
 * 
 * This code is provided for evaluation purposes only as part of a technical assessment.
 */

#pragma once

#include <iostream>
#include <chrono>

namespace Ouch
{
    class Timer
    {
    public:
        explicit Timer(std::string_view name = "")
            : name_(name)
        {
        }

        ~Timer()
        {
            auto end_time = std::chrono::steady_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time_);
            std::cout << "Elapsed time" << (name_.empty() ? "" : (" (" + name_ + ')')) << ": " << duration.count()
                      << " ms\n";
        }

    private:
        std::string name_;
        std::chrono::steady_clock::time_point start_time_{std::chrono::steady_clock::now()};
    };
} // namespace Ouch