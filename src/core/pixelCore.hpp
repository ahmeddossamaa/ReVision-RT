#pragma once

struct PixelCore {
    float importanceBase = 0.0f;
    float importanceCurrent = 0.0f;
    float importanceSnapshot = 0.0f;
    float energy = 0.0f;

    float currentMotion = 0.0f;  // Fast-decaying motion
    float motionResidue = 0.0f;  // Slow-decaying memory
    float motionAccumulator = 0.0f;
    
    int  seamId      = -1;
    bool energyDirty = true;
    
    PixelCore* seamUp = nullptr;
    PixelCore* seamDown = nullptr;

    int originalX = -1;
    int originalY = -1;
    
    bool isValid() const { return originalX >= 0 && originalY >= 0; }
    
    bool hasSeamConnection() const { return seamUp != nullptr || seamDown != nullptr; }
    
    void clearSeamLinks() { seamUp = nullptr; seamDown = nullptr; }
    void setPosition(int x, int y) { if (x >= 0 && y >= 0) { originalX = x; originalY = y; } }
    
    bool linkSeamUp(PixelCore* pixel) { if (!pixel || !pixel->isValid()) return false; seamUp = pixel; return true; }
    bool linkSeamDown(PixelCore* pixel) { 
        if (!pixel || !pixel->isValid()) return false;
        
        seamDown = pixel;

        return true;
    }
};