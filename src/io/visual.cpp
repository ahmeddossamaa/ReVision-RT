#include "visual.hpp"

VisualDebug::VisualDebug(int w, int h) : width(w), height(h) {
    overlay = cv::Mat::zeros(height, width, CV_8UC3);
}

void VisualDebug::clear() {
    overlay.setTo(cv::Scalar(0, 0, 0));
}

void VisualDebug::draw_seam_path(const std::vector<int>& seam_x, const std::vector<int>& seam_y) {
    for (size_t i = 0; i < seam_x.size() && i < seam_y.size(); ++i) {
        if (seam_x[i] >= 0 && seam_x[i] < width && seam_y[i] >= 0 && seam_y[i] < height) {
            cv::circle(overlay, cv::Point(seam_x[i], seam_y[i]), 1, cv::Scalar(0, 255, 0), -1);
        }
    }
    
    for (size_t i = 1; i < seam_x.size() && i < seam_y.size(); ++i) {
        if (seam_x[i-1] >= 0 && seam_x[i-1] < width && seam_y[i-1] >= 0 && seam_y[i-1] < height &&
            seam_x[i] >= 0 && seam_x[i] < width && seam_y[i] >= 0 && seam_y[i] < height) {
            cv::line(overlay, cv::Point(seam_x[i-1], seam_y[i-1]), cv::Point(seam_x[i], seam_y[i]), cv::Scalar(0, 255, 0), 1);
        }
    }
}

void VisualDebug::draw_motion_vectors(float velocity_x[][1080], float velocity_y[][1080], int step) {
    for (int y = 0; y < height; y += step) {
        for (int x = 0; x < width; x += step) {
            float vx = velocity_x[x][y];
            float vy = velocity_y[x][y];
            
            if (vx*vx + vy*vy > 0.01f) {
                cv::Point start(x, y);
                cv::Point end(x + static_cast<int>(vx * 10), y + static_cast<int>(vy * 10));
                cv::arrowedLine(overlay, start, end, cv::Scalar(255, 0, 0), 1);
            }
        }
    }
}

void VisualDebug::draw_importance_map(float importance[][1080], float min_val, float max_val) {
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            float normalized = (importance[x][y] - min_val) / (max_val - min_val);
            normalized = std::max(0.0f, std::min(1.0f, normalized));
            
            int intensity = static_cast<int>(normalized * 255);
            overlay.at<cv::Vec3b>(y, x) = cv::Vec3b(0, 0, intensity);
        }
    }
}

void VisualDebug::draw_valid_pixels(bool is_valid[][1080]) {
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            if (!is_valid[x][y]) {
                overlay.at<cv::Vec3b>(y, x) = cv::Vec3b(128, 128, 128);
            }
        }
    }
}

cv::Mat VisualDebug::get_overlay() const {
    return overlay.clone();
}

void VisualDebug::show(const std::string& window_name) {
    cv::imshow(window_name, overlay);
}

void VisualDebug::save(const std::string& filename) {
    cv::imwrite(filename, overlay);
}