#pragma once
#include <variant>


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

    struct Quad {
        point3 Q;
        vec3 u, v;
        vec3 normal;
        double D;
        vec3 w;
    };

    inline Quad makeQuad(const vec3& Q, const vec3& u, const vec3& v) {
        auto n = glm::cross(u, v);
        auto normal = glm::normalize(n);
        Quad quad{ .Q = Q, .u = u, .v = v, .normal = normal, .D = glm::dot(normal, Q), .w = n / glm::dot(n, n) };
        return quad;
    }

    using PrimitiveVariant = std::variant<Sphere, Quad>;

    struct Primitive {
        PrimitiveVariant data;
    };
}
