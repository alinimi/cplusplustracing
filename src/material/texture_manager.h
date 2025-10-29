#pragma once

#include <variant>
#include <vector>
#include <material/texture.h>
#include <geometry/interval.h>


namespace render {
    using TextureVariant = std::variant<CheckerTexture, SolidTexture, ImageTexture, NoiseTexture>;

    class TextureManager {
    public:
        TextureID add(TextureVariant texture) {
            textures.push_back(std::move(texture));
            return textures.size() - 1;
        }

        color sample(TextureID id, vec2 uv, point3 pos) const {
            const auto& tex = textures[id];
            return std::visit([&](auto&& t) -> vec3 {
                using T = std::decay_t<decltype(t)>;

                if constexpr (std::is_same_v<T, SolidTexture>)
                    return t.albedo;

                else if constexpr (std::is_same_v<T, CheckerTexture>) {
                    const auto xInteger = int(std::floor(t.scale_inv * pos.x));
                    const auto yInteger = int(std::floor(t.scale_inv * pos.y));
                    const auto zInteger = int(std::floor(t.scale_inv * pos.z));
                    const bool isEven = (xInteger + yInteger + zInteger) % 2 == 0;
                    return isEven ? sample(t.even, uv, pos) : sample(t.odd, uv, pos);
                }

                else if constexpr (std::is_same_v<T, ImageTexture>) {
                    // If we have no texture data, then return solid cyan as a debugging aid.
                    if (t.image.height() <= 0) return color(0, 1, 1);

                    // Clamp input texture coordinates to [0,1] x [1,0]
                    auto u = geom::Interval(0, 1).clamp(uv[0]);
                    auto v = 1.0 - geom::Interval(0, 1).clamp(uv[1]);  // Flip V to image coordinates

                    auto i = int(u * t.image.width());
                    auto j = int(v * t.image.height());
                    auto pixel = t.image.pixel_data(i, j);

                    return color(pixel[0], pixel[1], pixel[2]);
                }
                else if constexpr (std::is_same_v<T, NoiseTexture>) {
                    return color(.5, .5, .5) * (1 + std::sin(t.scale * pos.z + 10 * t.noise_gen.turbulence3D(pos, 7)));
                }
                }, tex);
        }

    private:
        std::vector<TextureVariant> textures;
    };
}

