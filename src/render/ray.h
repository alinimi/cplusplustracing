#pragma once


#include <common/common.h>
#include <geometry/geometry.h>

namespace render {

    class Ray {
    public:
        constexpr Ray(
            point3 origin,
            vec3 direction,
            double time,
            color attenuation,
            int index,
            int depth
        ) :
            origin(origin), direction(direction), time(time), attenuation(attenuation), index(index), depth(depth)
        {
        }

        constexpr Ray(
            point3 origin,
            vec3 direction,
            color attenuation,
            int index,
            int depth
        ) :
            origin(origin), direction(direction), time(0), attenuation(attenuation), index(index), depth(depth)
        {
        }

        constexpr Ray scattered(
            point3 new_origin,
            vec3 new_direction,
            color new_attenuation
        ) const
        {
            return Ray(new_origin, new_direction, time, new_attenuation, index, depth - 1);
        }

        Ray transformed(mat4 transform
        ) const
        {
            return Ray(
                geom::transform_as_point(transform, origin),
                geom::transform_as_vector(transform, direction),
                time,
                attenuation,
                index,
                depth
            );
        }


        constexpr point3 at(double t) const {
            return origin + t * direction;
        }
        point3 origin;
        vec3 direction;
        double time;
        color attenuation;
        int index;
        int depth;
    };


}

// RAY_H