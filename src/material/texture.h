#ifndef TEXTURE_H
#define TEXTURE_H

#include "../common.h"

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
}

#endif