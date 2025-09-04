#pragma once
#include <opencv2/opencv.hpp>
#include <vector>

class VisualDebug {
private:
    cv::Mat overlay;
    int width, height;

public:
    VisualDebug(int w, int h);
    
    void clear();
    void draw_seam_path(const std::vector<int>& seam_x, const std::vector<int>& seam_y);
    void draw_motion_vectors(float velocity_x[][1080], float velocity_y[][1080], int step = 16);
    void draw_importance_map(float importance[][1080], float min_val = 0.0f, float max_val = 1.0f);
    void draw_valid_pixels(bool is_valid[][1080]);
    
    cv::Mat get_overlay() const;
    void show(const std::string& window_name = "Debug");
    void save(const std::string& filename);
};