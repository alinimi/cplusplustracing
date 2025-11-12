#pragma once

#define GLM_ENABLE_GTC
#include <common/common.h>
#include <glm/gtx/euler_angles.hpp>
#include <glm/ext/matrix_transform.hpp>

namespace geom {
    struct Transform {
        mat4 wto;
        mat4 otw;
    };
    //Euler angles, applied in yxz order
    inline Transform makeTransform(const vec3& offset, double yaw, double pitch, double roll) {
        auto otw = glm::yawPitchRoll(yaw, pitch, roll);
        otw = otw*glm::translate(mat4(1.0f), -offset);
        auto wto = glm::inverse(otw);
        return {wto,otw};

    }


}