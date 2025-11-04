#pragma once

#include <geometry/geometry.h>
#include <geometry/hittable.h>
#include <geometry/bounds.h>
#include <ecs/system.h>
#include <ecs/view.h>




namespace geom {
    struct BoundsUpdater {
        void operator()(const Sphere& sphere) const;
        void operator()(const Quad& quad) const;

        Bounds& bounds;
    };

    class BoundsUpdateSystem :public System {
    public:
        void update_bounds(View<Primitive, Bounds>& view) const;
    };
}
