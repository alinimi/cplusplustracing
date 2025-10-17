#pragma once


#include <cstdlib>
#include <iostream>
#include <optional>
#include <image/rtw_image.h>




class RTWImageLoader {
public:
    RTWImageLoader() {}

    const int floats_per_pixel = 3;
    std::optional<RTWImage> load(const char* image_filename);

private:
    std::optional<RTWImage> load_fname(const std::string& filename);

};

