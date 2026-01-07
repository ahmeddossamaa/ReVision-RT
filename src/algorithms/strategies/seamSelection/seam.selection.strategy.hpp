#pragma once

#include <vector>
#include <random>
#include <algorithm>
#include <utility>

class SeamSelectionStrategy {
public:
    virtual ~SeamSelectionStrategy() = default;
    
    // Select a seam from candidates based on their scores
    // Returns the index into packedPixels (the x coordinate)
    virtual int select(const std::vector<std::pair<float, int>>& candidates) = 0;
};