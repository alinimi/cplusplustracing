#pragma once

#include <common/common.h>
#include <geometry/interval.h>

namespace geom {
    // TODO: Clarify why the separation between Bounds and AABB exists: will we use local coordinates
    // for something? move AABB functionality to AABB
    // using AABB = std::array<Interval, 3>;
    struct AABB {
        constexpr AABB() {}

        constexpr AABB(Interval x_range, Interval y_range, Interval z_range) :
            x(x_range),
            y(y_range),
            z(z_range)
        {
            double delta = 0.0001;
            if (x.size() < delta) x = x.expand(delta);
            if (y.size() < delta) y = y.expand(delta);
            if (z.size() < delta) z = z.expand(delta);
        }

        Interval operator [](int dim) const {
            switch (dim) {
            case 0:
                return x;
            case 1:
                return y;
            case 2:
                return z;
            default:
                assert(false && "Accessing invalid dimension of AABB");
                throw;
            }
        }

        int longest_axis() {
            if (x.size() > y.size())
                return x.size() > z.size() ? 0 : 2;
            else
                return y.size() > z.size() ? 1 : 2;
        }

        Interval x = Interval::empty;
        Interval y = Interval::empty;
        Interval z = Interval::empty;
    };

    struct Bounds {
        constexpr Bounds() {}
        constexpr Bounds(AABB wb) : world_bounds(wb) {}
        constexpr Bounds(const vec3& minp, const vec3& maxp) :
            world_bounds({
                minp[0] < maxp[0] ? Interval(minp[0],maxp[0]) : Interval(maxp[0],minp[0]),
                minp[1] < maxp[1] ? Interval(minp[1],maxp[1]) : Interval(maxp[1],minp[1]),
                minp[2] < maxp[2] ? Interval(minp[2],maxp[2]) : Interval(maxp[2],minp[2])
                })
        {
        }
        constexpr Bounds(const Bounds& b1, const Bounds& b2)
        {
            world_bounds = {
                Interval(b1.world_bounds.x, b2.world_bounds.x),
                Interval(b1.world_bounds.y, b2.world_bounds.y),
                Interval(b1.world_bounds.z, b2.world_bounds.z)
            };
        }
        constexpr Bounds padded()
        {
            return  {
                {
                    Interval(world_bounds.x, world_bounds.x).expand(1e-5),
                    Interval(world_bounds.y, world_bounds.y).expand(1e-5),
                    Interval(world_bounds.z, world_bounds.z).expand(1e-5)
                }
            };
        }
        AABB world_bounds;
    };

}


