#pragma once

#include <common/common.h>
#include <image/rtw_image.h>

namespace render {
    using TextureID = uint32_t;

    struct SolidTexture {
        color albedo;
    };

    struct CheckerTexture {
        double scale_inv;
        TextureID even;
        TextureID odd;
    };

    struct ImageTexture {
        RTWImage image;
    };
}

