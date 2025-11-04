#include <system/bounds_update_system.h>

namespace geom {

    void BoundsUpdater::operator()(const Sphere& sphere) const {
        vec3 minp = sphere.center - vec3(sphere.radius, sphere.radius, sphere.radius);
        vec3 maxp = sphere.center + vec3(sphere.radius, sphere.radius, sphere.radius);
        if (near_zero(sphere.direction)) {
            bounds = Bounds(minp, maxp);
        }
        else {
            bounds = Bounds(
                Bounds(minp, maxp),
                Bounds(minp + sphere.direction, maxp + sphere.direction)
            );
        }
    }

    void BoundsUpdater::operator()(const Quad& quad) const {
        auto bbox_diagonal1 = Bounds(quad.Q, quad.Q + quad.u + quad.v);
        auto bbox_diagonal2 = Bounds(quad.Q + quad.u, quad.Q + quad.v);
        bounds = Bounds(bbox_diagonal1, bbox_diagonal2);
    }

    void BoundsUpdateSystem::update_bounds(View<Primitive, Bounds>& view) const {
        for (const auto& [e, primitive, bounds] : view)
        {
            std::visit(BoundsUpdater{ bounds }, primitive.data);
        }
    }
}