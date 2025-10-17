#pragma once

#include <material/texture.h>
#include <common/common.h>

namespace render {
  struct Material {
    TextureID texture;
    double metallic;
    double dielectric;
    double fuzz = 0.;
    double refraction_index = 1.;
  };

}

