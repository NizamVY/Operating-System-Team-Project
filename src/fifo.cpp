#include "fifo.hpp"

#include <stdexcept>

SimulationResult simulateFIFO(const SimulationInput& input) {
    SimulationResult result;

    if (input.frameCount <= 0) {
        throw std::invalid_argument("Frame count must be greater than zero.");
    }

    std::vector<int> frames;
    frames.reserve(input.frameCount);

    int nextVictim = 0;

    for (int page : input.references) {
        bool isHit = false;

        for (int framePage : frames) {
            if (framePage == page) {
                isHit = true;
                break;
            }
        }

        if (isHit) {
            ++result.hits;
        } else {
            ++result.faults;

            if (static_cast<int>(frames.size()) < input.frameCount) {
                frames.push_back(page);
            } else {
                frames[nextVictim] = page;
                nextVictim = (nextVictim + 1) % input.frameCount;
            }
        }

        StepResult step;
        step.pageNumber = page;
        step.isHit = isHit;
        step.frames = frames;

        result.steps.push_back(step);
    }

    return result;
}
