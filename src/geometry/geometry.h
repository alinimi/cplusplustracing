#pragma once
#include <common/common.h>

namespace geom {
    inline constexpr double degrees_to_radians(double degrees) {
        return degrees * M_PI / 180.;
    }

    vec3 random_vec3(RNG& rng);

    vec3 random_vec3(double min, double max, RNG& rng);

    vec3 random_unit_vector(RNG& rng);

    vec3 random_in_unit_disk(RNG& rng);

    vec3 random_on_hemisphere(const vec3& n, RNG& rng);

    inline constexpr vec3 reflect(const vec3& v, const vec3& n) {
        return v - 2 * glm::dot(v, n) * n;
    }

    vec3 refract(const vec3& uv, const vec3& n, double etai_over_etat);

    inline constexpr vec3 offset(const vec3& p, const vec3& dir, double m) {
        return p + dir * m;
    }

    inline constexpr double reflectance(double cosine, double refraction_index) {
        // Use Schlick's approximation for reflectance.
        auto r0 = (1 - refraction_index) / (1 + refraction_index);
        r0 = r0 * r0;
        return r0 + (1 - r0) * std::pow((1 - cosine), 5);
    }

    inline constexpr bool near_zero(const vec3& n) {
        auto s = 1e-8;
        return (std::fabs(n.x) < s) && (std::fabs(n.y) < s) && (std::fabs(n.z) < s);
    }

    inline constexpr point3 transform_as_point(const mat4& transform, point3 point) {
        return transform * vec4(point, 1.0);
    }

    inline constexpr vec3 transform_as_vector(const mat4& transform, vec3 vec) {
        return transform * vec4(vec, 0.0);
    }
}