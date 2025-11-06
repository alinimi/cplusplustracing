#pragma once

#include <geometry/geometry.h>
#include <render/ray.h>

namespace render {

    struct CameraInitParams {
        const int image_width;
        const int samples_per_pixel = 10;
        const int max_depth = 100;
        const point3 lookfrom;
        const point3 lookat;
        const vec3 vup{ 0., 1., 0. };
        const double aspect_ratio = 16. / 9.;
        const double vfov = 20.;
        const double defocus_angle = 0.;
        const double focus_dist = 10.;
        const color background_color{ .0,.0,.0 };
    };

    struct Camera {
        Camera(
            CameraInitParams params
        ) :
            width(params.image_width),
            height(std::max<int>(params.image_width / params.aspect_ratio, 1)),
            camera_center(params.lookfrom),
            w(glm::normalize(params.lookfrom - params.lookat)),
            u(glm::normalize(glm::cross(params.vup, w))),
            v(glm::cross(w, u)),
            defocus_angle(params.defocus_angle),
            samples_per_pixel(params.samples_per_pixel),
            max_depth(params.max_depth),
            background_color(params.background_color)
        {
            const auto theta = geom::degrees_to_radians(params.vfov);
            const auto h = std::tan(theta / 2);
            const auto viewport_height = 2 * h * params.focus_dist;

            const auto viewport_width = viewport_height * (double(width) / height);

            // Calculate the vectors across the horizontal and down the vertical viewport edges.
            const vec3 viewport_u = viewport_width * u;    // Vector across viewport horizontal edge
            const vec3 viewport_v = viewport_height * -v;  // Vector down viewport vertical edge

            // Calculate the horizontal and vertical delta vectors from pixel to pixel.
            pixel_delta_u = viewport_u * (1.0 / width);
            pixel_delta_v = viewport_v * (1.0 / height);

            // Calculate the location of the upper left pixel.
            const auto viewport_upper_left = params.lookfrom - (params.focus_dist * w) - viewport_u / 2. - viewport_v / 2.;
            pixel_00_loc = viewport_upper_left + 0.5 * (pixel_delta_u + pixel_delta_v);

            const auto defocus_radius = params.focus_dist * std::tan(geom::degrees_to_radians(defocus_angle / 2));
            defocus_disk_u = u * defocus_radius;
            defocus_disk_v = v * defocus_radius;
        }

        point3 defocus_disk_sample(RNG& rng) const {
            // Returns a random point in the camera defocus disk.
            auto p = geom::random_in_unit_disk(rng);
            return camera_center + (p[0] * defocus_disk_u) + (p[1] * defocus_disk_v);
        }

        Ray get_ray(int i, int j, RNG& rng) const {
            assert(i >= 0 && i < width && j >= 0 && j < height && "tile limits out of bounds");
            const double offset_x = rng.random_double(-0.5, 0.5);
            const double offset_y = rng.random_double(-0.5, 0.5);
            const auto pixel_sample = pixel_00_loc + ((double(i) + offset_x) * pixel_delta_u) + ((double(j) + offset_y) * pixel_delta_v);
            const auto ray_origin = (defocus_angle <= 0) ? camera_center : defocus_disk_sample(rng);
            const auto ray_direction = glm::normalize(pixel_sample - ray_origin);
            const auto ray_time = rng.random_double();
            return Ray(ray_origin, ray_direction, ray_time, color(1., 1., 1.), j * width + i, max_depth);
        } // Ray from the camera center through the pixel center

        int width, height;
        int samples_per_pixel; // Count of random samples for each pixel
        int max_depth; // Maximum number of ray bounces into scene
        vec3 camera_center; // Center of the camera
        vec3   w, u, v;              // Camera frame basis vectors
        vec3 pixel_00_loc; // Location of the upper left pixel
        vec3 pixel_delta_u; // Delta vector across the horizontal viewport edge
        vec3 pixel_delta_v; // Delta vector down the vertical viewport edge
        double defocus_angle;
        vec3 defocus_disk_u, defocus_disk_v;
        color background_color;
    };


}
// CAMERA_H