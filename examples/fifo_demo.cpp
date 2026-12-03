#include "fifo.hpp"

#include <iomanip>
#include <iostream>

void printResult(const SimulationResult& result, int frameCount) {
    std::cout << "Step  Page  Result  Frames\n";
    std::cout << "----  ----  ------  ";

    for (int i = 0; i < frameCount; ++i) {
        std::cout << "-- ";
    }

    std::cout << '\n';

    int stepNumber = 1;

    for (const StepResult& step : result.steps) {
        std::cout << std::left << std::setw(6) << stepNumber
                  << std::setw(6) << step.pageNumber
                  << std::setw(8) << (step.isHit ? "HIT" : "FAULT")
                  << "[";

        for (std::size_t i = 0; i < static_cast<std::size_t>(frameCount); ++i) {
            if (i < step.frames.size()) {
                std::cout << step.frames[i];
            } else {
                std::cout << '-';
            }

            if (i + 1 < static_cast<std::size_t>(frameCount)) {
                std::cout << ' ';
            }
        }

        std::cout << "]\n";
        ++stepNumber;
    }

    const int totalRequests = static_cast<int>(result.steps.size());
    const double faultRate =
        totalRequests == 0 ? 0.0 : (100.0 * result.faults) / totalRequests;

    std::cout << "\nTotal requests: " << totalRequests << '\n';
    std::cout << "Hits: " << result.hits << '\n';
    std::cout << "Faults: " << result.faults << '\n';
    std::cout << std::fixed << std::setprecision(2)
              << "Fault rate: " << faultRate << "%\n";
}

int main() {
    SimulationInput input;
    input.frameCount = 3;
    input.references = {1, 3, 5, 1, 7, 2, 1, 8, 5, 2, 3, 1};

    try {
        SimulationResult result = simulateFIFO(input);
        printResult(result, input.frameCount);
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
