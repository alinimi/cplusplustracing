#pragma once


#include<memory>


class RTWImage {
public:
    RTWImage() = default;
    RTWImage(int w, int h, std::unique_ptr<float, void(*)(void*)> data, int floats_per_pixel);
    RTWImage(RTWImage&&) = default;

    int width()  const;
    int height() const;

    float* pixel_data(int x, int y) const;

private:
    std::unique_ptr<float, void(*)(void*)> fdata{ nullptr, free };
    int image_width = 0;
    int image_height = 0;
    int floats_per_pixel = 3;

    int clamp(int x, int low, int high) const;
};


