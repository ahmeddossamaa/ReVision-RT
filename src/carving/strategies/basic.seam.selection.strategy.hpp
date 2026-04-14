#pragma once

#include "seam.selection.strategy.hpp"
#include <vector>
#include <algorithm>
#include <utility>

class BasicSeamSelectionStrategy : public SeamSelectionStrategy {
public:
    int select(const std::vector<std::pair<float, int>>& candidates) override {
        if (candidates.empty()) return -1;
        
        auto minIt = std::min_element(
            candidates.begin(), 
            candidates.end(),
            [](const auto& a, const auto& b) { return a.first < b.first; }
        );
        
        return minIt->second;
    }
};