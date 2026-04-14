#pragma once

#include "seam.selection.strategy.hpp"
#include <vector>
#include <random>
#include <algorithm>
#include <utility>

class RandomSeamSelectionStrategy : public SeamSelectionStrategy {
public:
    int select(const std::vector<std::pair<float, int>>& candidates) override {
        if (candidates.empty()) return -1;
        if (candidates.size() == 1) return candidates[0].second;
        
        std::uniform_int_distribution<> distr(0, candidates.size() - 1);
        return candidates[distr(gen_)].second;
    }
    
private:
    static inline std::random_device rd_{};
    static inline std::mt19937 gen_{rd_()};
};