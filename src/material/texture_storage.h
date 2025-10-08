#ifndef TEXTURE_STORAGE_H
#define TEXTURE_STORAGE_H

#include <variant>
#include <vector>
#include "texture.h"


namespace render {
    using TextureVariant = std::variant<CheckerTexture, SolidTexture>;

    class TextureStorage {
    public:
        TextureID add(TextureVariant texture) {
            textures.push_back(std::move(texture));
            return textures.size() - 1;
        }

        color sample(TextureID id, vec2 uv, vec3 pos) const {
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
                }, tex);
        }

    private:
        std::vector<TextureVariant> textures;
    };
}

#endif