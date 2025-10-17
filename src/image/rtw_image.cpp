#include <image/rtw_image.h>

RTWImage::RTWImage(int w, int h, std::unique_ptr<float, void(*)(void*)> data, int floats_per_pixel)
    : image_width(w), image_height(h), fdata(std::move(data)), floats_per_pixel(floats_per_pixel) {
}


int RTWImage::width()  const { return (fdata == nullptr) ? 0 : image_width; }
int RTWImage::height() const { return (fdata == nullptr) ? 0 : image_height; }

float* RTWImage::pixel_data(int x, int y) const {
    static float magenta[] = { 1.f, 0.f, 1.f };
    if (fdata == nullptr) return magenta;

    x = clamp(x, 0, image_width);
    y = clamp(y, 0, image_height);

    return fdata.get() + (y * image_width + x) * floats_per_pixel;
}


int RTWImage::clamp(int x, int low, int high) const{
    // Return the value clamped to the range [low, high).
    if (x < low) return low;
    if (x < high) return x;
    return high - 1;
}
