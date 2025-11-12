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

    struct Cube {
        std::array<Quad, 6> sides;
    };

    inline Cube makeCube(const point3& a, const point3& b) {
        auto min = point3(std::fmin(a.x, b.x), std::fmin(a.y, b.y), std::fmin(a.z, b.z));
        auto max = point3(std::fmax(a.x, b.x), std::fmax(a.y, b.y), std::fmax(a.z, b.z));

        auto dx = vec3(max.x - min.x, 0, 0);
        auto dy = vec3(0, max.y - min.y, 0);
        auto dz = vec3(0, 0, max.z - min.z);

        Cube c{ {
            makeQuad(point3(min.x, min.y, max.z), dx, dy), // front
            makeQuad(point3(max.x, min.y, max.z), -dz, dy), // right
            makeQuad(point3(max.x, min.y, min.z), -dx, dy), // back
            makeQuad(point3(min.x, min.y, min.z), dz, dy), // left
            makeQuad(point3(min.x, max.y, max.z), dx, -dz), // top
            makeQuad(point3(min.x, min.y, min.z), dx, dz), // bottom 
        } };
        return c;

        // sides[0] = makeQuad(point3(min.x, min.y, max.z), dx, dy); // front
        // sides[1] = makeQuad(point3(max.x, min.y, max.z), -dz, dy); // right
        // sides[2] = makeQuad(point3(max.x, min.y, min.z), -dx, dy); // back
        // sides[3] = makeQuad(point3(min.x, min.y, min.z), dz, dy); // left
        // sides[4] = makeQuad(point3(min.x, max.y, max.z), dx, -dz); // top
        // sides[5] = makeQuad(point3(min.x, min.y, min.z), dx, dz); // bottom 
    }


    using PrimitiveVariant = std::variant<Sphere, Quad, Cube>;

    struct Primitive {
        PrimitiveVariant data;
    };
}
