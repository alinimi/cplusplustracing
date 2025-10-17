#pragma once

#include <common/common.h>
#include <material/material.h>

namespace render {


    struct HitRecord {
        HitRecord(double t, point3 p, vec3 n, Ray r, vec2 uv) : t(t), p(p), uv(uv) {
            if (glm::dot(r.direction, n) >= 0) {
                normal = -n;
                front_face = false;
            }
            else {
                normal = n;
                front_face = true;
            }
        }
        double t;
        point3 p;
        vec3 normal;
        bool front_face;
        Material mat;
        vec2 uv;
    };

}
 //HIT_RECORD_H
