#pragma once


#include <common.h>
namespace geom {
    struct Sphere {
        point3 center;
        double radius;
        vec3 direction{ 0.,0.,0. };
        static vec2 compute_uv(vec3 p) {
            auto theta = std::acos(-p.y);
            auto phi = std::atan2(-p.z, p.x) + M_PI;
            return { phi / (2 * M_PI),theta / M_PI };
        }
    };
}
