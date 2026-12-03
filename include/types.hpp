#ifndef TYPES_HPP
#define TYPES_HPP

#include <vector>

struct SimulationInput {
    int frameCount;
    std::vector<int> references;
};

struct StepResult {
    int pageNumber;
    bool isHit;
    std::vector<int> frames;
};

struct SimulationResult {
    std::vector<StepResult> steps;
    int hits = 0;
    int faults = 0;
};

#endif
