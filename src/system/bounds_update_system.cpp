#include <system/bounds_update_system.h>

namespace geom {

    void BoundsUpdater::operator()(const Sphere& sphere) const {
        const auto world_center = transform_as_point(transform.otw, sphere.center);
        const auto world_direction = transform_as_vector(transform.otw, sphere.direction);
        const point3 minp = world_center - point3(sphere.radius, sphere.radius, sphere.radius);
        const point3 maxp = world_center + point3(sphere.radius, sphere.radius, sphere.radius);
        if (near_zero(world_direction)) {
            bounds = Bounds(minp, maxp);
        }
        else {
            bounds = Bounds(
                Bounds(minp, maxp),
                Bounds(minp + world_direction, maxp + world_direction)
            );
        }
    }

    void BoundsUpdater::operator()(const Quad& quad) const {
        const auto world_Q = transform_as_point(transform.otw, quad.Q);
        const auto world_u = transform_as_vector(transform.otw, quad.u);
        const auto world_v = transform_as_vector(transform.otw, quad.v);
        const auto bbox_diagonal1 = Bounds(world_Q, world_Q + world_u + world_v);
        const auto bbox_diagonal2 = Bounds(world_Q + world_u, world_Q + world_v);
        bounds = Bounds(bbox_diagonal1, bbox_diagonal2);
    }

    void BoundsUpdater::operator()(const Cube& cube) const {
        const auto local_min = cube.sides[5].Q;
        const auto local_max = cube.sides[4].Q + cube.sides[4].u;

        point3 min(infinity, infinity, infinity);
        point3 max(-infinity, -infinity, -infinity);
        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 2; j++) {
                for (int k = 0; k < 2; k++) {
                    const auto x = i * local_max.x + (1 - i) * local_min.x;
                    const auto y = j * local_max.y + (1 - j) * local_min.y;
                    const auto z = k * local_max.z + (1 - k) * local_min.z;

                    const auto world_corner = transform_as_point(transform.otw, { x,y,z });

                    for (int c = 0; c < 3; c++) {
                        min[c] = std::fmin(min[c], world_corner[c]);
                        max[c] = std::fmax(max[c], world_corner[c]);
                    }
                }
            }
        }
        bounds = Bounds(min, max);
        // bounds = Bounds(cube.sides[5].Q, cube.sides[4].Q + cube.sides[4].u);
    }


    void BoundsUpdateSystem::update_bounds(View<Primitive, Transform, Bounds>& view) const {
        for (const auto& [e, primitive, transform, bounds] : view)
        {
            std::visit(BoundsUpdater{ bounds, transform }, primitive.data);
        }
    }
}