#ifndef MATERIAL_H
#define MATERIAL_H

#include "texture.h"
#include "../common.h"

namespace render {
  struct Material {
    TextureID texture;
    double metallic;
    double dielectric;
    double fuzz = 0.;
    double refraction_index = 1.;
  };

}

#endif