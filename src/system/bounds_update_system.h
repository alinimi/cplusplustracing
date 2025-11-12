#pragma once

#include <geometry/bounds.h>
#include <geometry/geometry.h>
#include <geometry/hittable.h>
#include <geometry/transform.h>
#include <ecs/system.h>
#include <ecs/view.h>


namespace geom {
    struct BoundsUpdater {
        void operator()(const Sphere& sphere) const;
        void operator()(const Quad& quad) const;
        void operator()(const Cube& quad) const;

        Bounds& bounds;
        const Transform& transform;
    };

    class BoundsUpdateSystem :public System {
    public:
        void update_bounds(View<Primitive, Transform, Bounds>& view) const;
    };
}
