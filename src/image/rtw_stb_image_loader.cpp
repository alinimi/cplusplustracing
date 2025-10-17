#include <image/rtw_stb_image_loader.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>


std::optional<RTWImage> RTWImageLoader::load(const char* image_filename) {
    // Loads image data from the specified file. If the RTW_IMAGES environment variable is
    // defined, looks only in that directory for the image file. If the image was not found,
    // searches for the specified image file first from the current directory, then in the
    // images/ subdirectory, then the _parent's_ images/ subdirectory, and then _that_
    // parent, on so on, for six levels up. If the image was not loaded successfully,
    // width() and height() will return 0.

    auto filename = std::string(image_filename);

    // Hunt for the image file in some likely locations.
    if (auto img = load_fname(filename)) return img;
    if (auto img = load_fname("images/" + filename)) return img;
    if (auto img = load_fname("../images/" + filename)) return img;
    if (auto img = load_fname("../../images/" + filename)) return img;
    if (auto img = load_fname("../../../images/" + filename)) return img;
    if (auto img = load_fname("../../../../images/" + filename)) return img;
    if (auto img = load_fname("../../../../../images/" + filename)) return img;
    if (auto img = load_fname("../../../../../../images/" + filename)) return img;

    std::cerr << "ERROR: Could not load image file '" << image_filename << "'.\n";
    return std::nullopt;
}



std::optional<RTWImage> RTWImageLoader::load_fname(const std::string& filename) {
    // Loads the linear (gamma=1) image data from the given file name. Returns true if the
    // load succeeded. The resulting data buffer contains the three [0.0, 1.0]
    // floating-point values for the first pixel (red, then green, then blue). Pixels are
    // contiguous, going left to right for the width of the image, followed by the next row
    // below, for the full height of the image.

    auto n = floats_per_pixel; // Dummy out parameter: original components per pixel
    int image_width, image_height;
    auto fdata = stbi_loadf(filename.c_str(), &image_width, &image_height, &n, floats_per_pixel);
    if (fdata == nullptr) return std::nullopt;

    std::unique_ptr<float, void(*)(void*)> data(fdata, stbi_image_free);
    return { { image_width,image_height,std::move(data), floats_per_pixel } };
}
