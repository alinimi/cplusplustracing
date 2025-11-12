#include <geometry/geometry.h>
#include <geometry/transform.h>


namespace geom {

    vec3 random_vec3(RNG& rng) {
        return vec3(rng.random_double(), rng.random_double(), rng.random_double());
    }

    vec3 random_vec3(double min, double max, RNG& rng) {
        return vec3(rng.random_double(min, max), rng.random_double(min, max), rng.random_double(min, max));
    }

    vec3 random_unit_vector(RNG& rng) {
        auto p = random_vec3(-1., 1., rng);
        while (glm::length2(p) > 1 || glm::length2(p) <= 1e-160) {
            p = random_vec3(-1., 1., rng);
        }
        return p / glm::length(p);
    }

    vec3 random_in_unit_disk(RNG& rng) {
        while (true) {
            auto p = vec3(rng.random_double(-1, 1), rng.random_double(-1, 1), 0);
            if (glm::length2(p) < 1)
                return p;
        }
    }

    vec3 random_on_hemisphere(const vec3& n, RNG& rng) {
        vec3 unit_vector = random_unit_vector(rng);
        if (glm::dot(unit_vector, n) < 0) {
            return -unit_vector;
        }
        return unit_vector;
    }

    vec3 refract(const vec3& uv, const vec3& n, double etai_over_etat) {
        auto cos_theta = std::fmin(glm::dot(-uv, n), 1.0);
        vec3 r_out_perp = etai_over_etat * (uv + cos_theta * n);
        vec3 r_out_parallel = -std::sqrt(std::fabs(1.0 - glm::length2(r_out_perp))) * n;
        return r_out_perp + r_out_parallel;
    }

    // point3 translate(const point3& p, const geom::Transform& t) {

    // }
    // vec3 rotate(const vec3& p, const geom::Transform& t) {
    //     return vec3(
    //         (t.cos_theta * p.x) + (t.sin_theta * p.z),
    //         p.y,
    //         (-t.sin_theta * p.x) + (t.cos_theta * p.z)
    //     );
    // }


}