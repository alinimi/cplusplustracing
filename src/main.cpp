#include <chrono>
#include <iostream>
#include <vector>




#include <glm/glm.hpp>
#include <algorithm/perlin.h>
#include <ecs/ECS.h>
#include <geometry/bounds.h>
#include <geometry/hittable.h>
#include <material/material.h>
#include <material/texture_manager.h>
#include <system/bounds_update_system.h>
#include <system/bvh_system.h>
#include <system/render_system.h>


#include <image/rtw_stb_image_loader.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>



int bouncing_spheres() {
    ECS ecs;

    RNG rng = RNG(3);

    ecs.registerComponent<geom::Sphere>();
    ecs.registerComponent<render::Material>();
    ecs.registerComponent<geom::Bounds>();

    auto& renderSystem = ecs.registerSystem<render::RenderSystem>();
    auto& boundsSystem = ecs.registerSystem<geom::BoundsUpdateSystem>();
    auto& bvhSystem = ecs.registerSystem<geom::BVHSystem>();
    EntityManager entityManager;

    render::TextureManager textures;
    render::TextureID white = textures.add(render::SolidTexture{ .albedo{.9,.9,.9} });
    render::TextureID green = textures.add(render::SolidTexture{ .albedo{.2,.3,.1} });
    render::TextureID checkered = textures.add(render::CheckerTexture{ .scale_inv = 3.125 * 2.,.even = white,.odd = green });

    const Entity firstSphere = ecs.createEntity();
    ecs.addComponent(firstSphere, geom::Sphere{ .center{0., 1., 0.}, .radius = 1. });
    ecs.addComponent(firstSphere, render::Material{ .dielectric = 1., .refraction_index = 1.5 });
    ecs.addComponent(firstSphere, geom::Bounds{});

    const Entity secondSphere = ecs.createEntity();
    ecs.addComponent(secondSphere, geom::Sphere{ .center{-4., 1., 0.}, .radius = 1. });
    ecs.addComponent(secondSphere, render::Material{ .texture = textures.add(render::SolidTexture({0.4, 0.2, 0.1})) });
    ecs.addComponent(secondSphere, geom::Bounds{});

    const Entity thirdSphere = ecs.createEntity();
    ecs.addComponent(thirdSphere, geom::Sphere{ .center{4., 1., 0.}, .radius = 1. });
    ecs.addComponent(thirdSphere, render::Material{
        .texture = textures.add(render::SolidTexture({0.7, 0.6, 0.5})),
        .metallic = 1.
        });
    ecs.addComponent(thirdSphere, geom::Bounds{});

    const Entity ground = ecs.createEntity();
    ecs.addComponent(ground, geom::Sphere{ .center{0., -1000., 0.}, .radius = 1000. });
    ecs.addComponent(ground, render::Material{ .texture = checkered });
    ecs.addComponent(ground, geom::Bounds{});

    for (int a = -11; a < 11; a++) {
        for (int b = -11; b < 11; b++) {
            auto choose_mat = rng.random_double();
            point3 center(a + 0.9 * rng.random_double(), 0.2, b + 0.9 * rng.random_double());

            const Entity sphere = ecs.createEntity();

            if ((center - point3(4, 0.2, 0)).length() > 0.9) {

                if (choose_mat < 0.8) {
                    // diffuse
                    const color albedo = geom::random_vec3(rng) * geom::random_vec3(rng);
                    const auto direction = vec3(0, rng.random_double(0, .5), 0);
                    ecs.addComponent(sphere, geom::Sphere{ .center = center, .radius = 0.2 , .direction = direction });
                    ecs.addComponent(sphere, render::Material{ .texture = textures.add(render::SolidTexture(albedo)) });
                    ecs.addComponent(sphere, geom::Bounds{});
                }
                else if (choose_mat < 0.95) {
                    // metal
                    const color albedo = geom::random_vec3(rng);
                    const auto fuzz = rng.random_double(0, 0.5);
                    ecs.addComponent(sphere, geom::Sphere{ .center = center, .radius = 0.2 });
                    ecs.addComponent(sphere, render::Material{
                        .texture = textures.add(render::SolidTexture(albedo)),
                        .metallic = 1.,
                        .fuzz = fuzz
                        });
                    ecs.addComponent(sphere, geom::Bounds{});
                }
                else {
                    // glass
                    ecs.addComponent(sphere, geom::Sphere{ .center = center, .radius = 0.2 });
                    ecs.addComponent(sphere, render::Material{ .dielectric = 1., .refraction_index = 1.5 });
                    ecs.addComponent(sphere, geom::Bounds{});
                }
            }
        }
    }

    const int channels = 3; // RGB

    render::Camera cam({
        .image_width = 1200,
        .lookfrom{ 13., 2., 3. },
        .lookat{ 0., 0., 0. },
        .defocus_angle = .6
        });

    // TODO: implement view cache invalidation, probably via registration in the ecs
    geom::BoundsView bounds_view{
            ecs.getComponentArray<geom::Sphere>(),
            ecs.getComponentArray<geom::Bounds>()
    };

    render::RenderBVHView bvh_view{
            ecs.getComponentArray<geom::Sphere>(),
            ecs.getComponentArray<render::Material>(),
            ecs.getComponentArray<geom::Bounds>()
    };

    boundsSystem.update_bounds(bounds_view);
    auto bvh = bvhSystem.build(bvh_view, rng);

    auto t1 = std::chrono::high_resolution_clock::now();
    const auto image = renderSystem.render_ecs(
        ecs,
        bvh,
        textures,
        cam,
        rng
    );
    auto t2 = std::chrono::high_resolution_clock::now();
    auto sec = std::chrono::duration_cast<std::chrono::seconds>(t2 - t1);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1);

    std::clog << "render took " << sec.count() << "s " << (ms - sec).count() << "ms" << std::endl;
    std::clog << "Image data created successfully!" << std::endl;

    if (stbi_write_hdr("../../dummy.hdr", cam.width, cam.height, channels, image.data())) {
        std::clog << "Saved dummy.hdr successfully!" << std::endl;
    }
    else {
        std::cerr << "Failed to save dummy.hdr!" << std::endl;
        return 1;
    }

    return 0;

}

int checkered_spheres() {
    ECS ecs;

    RNG rng = RNG(3);

    ecs.registerComponent<geom::Sphere>();
    ecs.registerComponent<render::Material>();
    ecs.registerComponent<geom::Bounds>();

    auto& renderSystem = ecs.registerSystem<render::RenderSystem>();
    auto& boundsSystem = ecs.registerSystem<geom::BoundsUpdateSystem>();
    auto& bvhSystem = ecs.registerSystem<geom::BVHSystem>();
    EntityManager entityManager;

    render::TextureManager textures;
    render::TextureID green = textures.add(render::SolidTexture{ .albedo{.2,.3,.1} });
    render::TextureID white = textures.add(render::SolidTexture{ .albedo{.9,.9,.9} });
    render::TextureID checkered = textures.add(render::CheckerTexture{ .scale_inv = 3.125,.even = green,.odd = white });

    const Entity firstSphere = ecs.createEntity();
    ecs.addComponent(firstSphere, geom::Sphere{ .center{0., -10., 0.}, .radius = 10. });
    ecs.addComponent(firstSphere, render::Material{ .texture = checkered });
    ecs.addComponent(firstSphere, geom::Bounds{});

    const Entity secondSphere = ecs.createEntity();
    ecs.addComponent(secondSphere, geom::Sphere{ .center{0., 10., 0.}, .radius = 10. });
    ecs.addComponent(secondSphere, render::Material{ .texture = checkered });
    ecs.addComponent(secondSphere, geom::Bounds{});


    const int channels = 3; // RGB

    render::Camera cam({
        .image_width = 400,
        .samples_per_pixel = 100,
        .max_depth = 50,
        .lookfrom{ 13., 2., 3. },
        .lookat{ 0., 0., 0. },
        });

    // TODO: implement view cache invalidation, probably via registration in the ecs
    geom::BoundsView bounds_view{
            ecs.getComponentArray<geom::Sphere>(),
            ecs.getComponentArray<geom::Bounds>()
    };

    render::RenderBVHView bvh_view{
            ecs.getComponentArray<geom::Sphere>(),
            ecs.getComponentArray<render::Material>(),
            ecs.getComponentArray<geom::Bounds>()
    };

    boundsSystem.update_bounds(bounds_view);
    auto bvh = bvhSystem.build(bvh_view, rng);

    auto t1 = std::chrono::high_resolution_clock::now();
    const auto image = renderSystem.render_ecs(
        ecs,
        bvh,
        textures,
        cam,
        rng
    );
    auto t2 = std::chrono::high_resolution_clock::now();
    auto sec = std::chrono::duration_cast<std::chrono::seconds>(t2 - t1);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1);

    std::clog << "render took " << sec.count() << "s " << (ms - sec).count() << "ms" << std::endl;
    std::clog << "Image data created successfully!" << std::endl;

    if (stbi_write_hdr("../../dummy.hdr", cam.width, cam.height, channels, image.data())) {
        std::clog << "Saved dummy.hdr successfully!" << std::endl;
    }
    else {
        std::cerr << "Failed to save dummy.hdr!" << std::endl;
        return 1;
    }
    return 0;
}

int earth() {
    ECS ecs;

    RNG rng = RNG(3);

    ecs.registerComponent<geom::Sphere>();
    ecs.registerComponent<render::Material>();
    ecs.registerComponent<geom::Bounds>();

    auto& renderSystem = ecs.registerSystem<render::RenderSystem>();
    auto& boundsSystem = ecs.registerSystem<geom::BoundsUpdateSystem>();
    auto& bvhSystem = ecs.registerSystem<geom::BVHSystem>();
    EntityManager entityManager;

    render::TextureManager textures;
    auto sat = RTWImageLoader().load("earthmap.jpg");
    if (!sat) {
        return 1;
    }

    render::TextureID earth_tex = textures.add(render::ImageTexture{ .image = std::move(*sat) });

    const Entity firstSphere = ecs.createEntity();
    ecs.addComponent(firstSphere, geom::Sphere{ .center{0., 0., 0.}, .radius = 2. });
    ecs.addComponent(firstSphere, render::Material{ .texture = earth_tex });
    ecs.addComponent(firstSphere, geom::Bounds{});

    const int channels = 3; // RGB

    render::Camera cam({
        .image_width = 400,
        .samples_per_pixel = 100,
        .max_depth = 50,
        .lookfrom{ 0., 0., 12. },
        .lookat{ 0., 0., 0. },
        });

    // TODO: implement view cache invalidation, probably via registration in the ecs
    geom::BoundsView bounds_view{
            ecs.getComponentArray<geom::Sphere>(),
            ecs.getComponentArray<geom::Bounds>()
    };

    render::RenderBVHView bvh_view{
            ecs.getComponentArray<geom::Sphere>(),
            ecs.getComponentArray<render::Material>(),
            ecs.getComponentArray<geom::Bounds>()
    };

    boundsSystem.update_bounds(bounds_view);
    auto bvh = bvhSystem.build(bvh_view, rng);

    auto t1 = std::chrono::high_resolution_clock::now();
    const auto image = renderSystem.render_ecs(
        ecs,
        bvh,
        textures,
        cam,
        rng
    );
    auto t2 = std::chrono::high_resolution_clock::now();
    auto sec = std::chrono::duration_cast<std::chrono::seconds>(t2 - t1);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1);

    std::clog << "render took " << sec.count() << "s " << (ms - sec).count() << "ms" << std::endl;
    std::clog << "Image data created successfully!" << std::endl;

    if (stbi_write_hdr("../../dummy.hdr", cam.width, cam.height, channels, image.data())) {
        std::clog << "Saved dummy.hdr successfully!" << std::endl;
    }
    else {
        std::cerr << "Failed to save dummy.hdr!" << std::endl;
        return 1;
    }
    return 0;
}



int perlin_spheres() {
    ECS ecs;

    RNG rng = RNG(3);

    ecs.registerComponent<geom::Sphere>();
    ecs.registerComponent<render::Material>();
    ecs.registerComponent<geom::Bounds>();

    auto& renderSystem = ecs.registerSystem<render::RenderSystem>();
    auto& boundsSystem = ecs.registerSystem<geom::BoundsUpdateSystem>();
    auto& bvhSystem = ecs.registerSystem<geom::BVHSystem>();
    EntityManager entityManager;

    render::TextureManager textures;

    render::TextureID perlin_tex = textures.add(render::NoiseTexture{ .noise_gen = algorithm::Perlin(rng) , .scale = 4 });

    const Entity firstSphere = ecs.createEntity();
    ecs.addComponent(firstSphere, geom::Sphere{ .center{0., -1000., 0.}, .radius = 1000. });
    ecs.addComponent(firstSphere, render::Material{ .texture = perlin_tex });
    ecs.addComponent(firstSphere, geom::Bounds{});

    const Entity secondSphere = ecs.createEntity();
    ecs.addComponent(secondSphere, geom::Sphere{ .center{0., 2., 0.}, .radius = 2. });
    ecs.addComponent(secondSphere, render::Material{ .texture = perlin_tex });
    ecs.addComponent(secondSphere, geom::Bounds{});

    const int channels = 3; // RGB

    render::Camera cam({
        .image_width = 400,
        .samples_per_pixel = 100,
        .max_depth = 50,
        .lookfrom{ 13., 2., 3. },
        .lookat{ 0., 0., 0. },
        });

    // TODO: implement view cache invalidation, probably via registration in the ecs
    geom::BoundsView bounds_view{
            ecs.getComponentArray<geom::Sphere>(),
            ecs.getComponentArray<geom::Bounds>()
    };

    render::RenderBVHView bvh_view{
            ecs.getComponentArray<geom::Sphere>(),
            ecs.getComponentArray<render::Material>(),
            ecs.getComponentArray<geom::Bounds>()
    };

    boundsSystem.update_bounds(bounds_view);
    auto bvh = bvhSystem.build(bvh_view, rng);

    auto t1 = std::chrono::high_resolution_clock::now();
    const auto image = renderSystem.render_ecs(
        ecs,
        bvh,
        textures,
        cam,
        rng
    );
    auto t2 = std::chrono::high_resolution_clock::now();
    auto sec = std::chrono::duration_cast<std::chrono::seconds>(t2 - t1);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1);

    std::clog << "render took " << sec.count() << "s " << (ms - sec).count() << "ms" << std::endl;
    std::clog << "Image data created successfully!" << std::endl;

    if (stbi_write_hdr("../../dummy.hdr", cam.width, cam.height, channels, image.data())) {
        std::clog << "Saved dummy.hdr successfully!" << std::endl;
    }
    else {
        std::cerr << "Failed to save dummy.hdr!" << std::endl;
        return 1;
    }
    return 0;
}


int main() {
    switch (4) {
    case 1: return bouncing_spheres();
    case 2: return checkered_spheres();
    case 3:  earth();
    case 4:  perlin_spheres();
        break;
    }
}