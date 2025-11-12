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

    ecs.registerComponent<geom::Primitive>();
    ecs.registerComponent<render::Material>();
    ecs.registerComponent<geom::Bounds>();
    ecs.registerComponent<geom::Transform>();

    auto& renderSystem = ecs.registerSystem<render::RenderSystem>();
    auto& boundsSystem = ecs.registerSystem<geom::BoundsUpdateSystem>();
    auto& bvhSystem = ecs.registerSystem<geom::BVHSystem>();
    EntityManager entityManager;

    render::TextureManager textures;
    render::TextureID white = textures.add(render::SolidTexture{ .albedo{.9,.9,.9} });
    render::TextureID green = textures.add(render::SolidTexture{ .albedo{.2,.3,.1} });
    render::TextureID checkered = textures.add(render::CheckerTexture{ .scale_inv = 3.125 * 2.,.even = white,.odd = green });

    const Entity firstSphere = ecs.createEntity();
    ecs.addComponent(firstSphere, geom::Primitive{ geom::Sphere{.center{0., 1., 0.}, .radius = 1. } });
    ecs.addComponent(firstSphere, render::Material{ .dielectric = 1., .refraction_index = 1.5 });
    ecs.addComponent(firstSphere, geom::Bounds{});
    ecs.addComponent(firstSphere, geom::makeTransform({0.,0.,0.},0.,0.,0.));

    const Entity secondSphere = ecs.createEntity();
    ecs.addComponent(secondSphere, geom::Primitive{ geom::Sphere{.center{-4., 1., 0.}, .radius = 1. } });
    ecs.addComponent(secondSphere, render::Material{ .albedo = textures.add(render::SolidTexture({0.4, 0.2, 0.1})) });
    ecs.addComponent(secondSphere, geom::Bounds{});
    ecs.addComponent(secondSphere, geom::makeTransform({0.,0.,0.},0.,0.,0.));

    const Entity thirdSphere = ecs.createEntity();
    ecs.addComponent(thirdSphere, geom::Primitive{ geom::Sphere{.center{4., 1., 0.}, .radius = 1. } });
    ecs.addComponent(thirdSphere, render::Material{
        .albedo = textures.add(render::SolidTexture({0.7, 0.6, 0.5})),
        .metallic = 1.
        });
    ecs.addComponent(thirdSphere, geom::Bounds{});
    ecs.addComponent(thirdSphere, geom::makeTransform({0.,0.,0.},0.,0.,0.));

    const Entity ground = ecs.createEntity();
    ecs.addComponent(ground, geom::Primitive{ geom::Sphere{.center{0., -1000., 0.}, .radius = 1000. } });
    ecs.addComponent(ground, render::Material{ .albedo = checkered });
    ecs.addComponent(ground, geom::Bounds{});
    ecs.addComponent(ground, geom::makeTransform({0.,0.,0.},0.,0.,0.));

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
                    ecs.addComponent(sphere, geom::Primitive{ geom::Sphere{.center = center, .radius = 0.2 , .direction = direction } });
                    ecs.addComponent(sphere, render::Material{ .albedo = textures.add(render::SolidTexture(albedo)) });
                    ecs.addComponent(sphere, geom::Bounds{});
                    ecs.addComponent(sphere, geom::makeTransform({0.,0.,0.},0.,0.,0.));
                }
                else if (choose_mat < 0.95) {
                    // metal
                    const color albedo = geom::random_vec3(rng);
                    const auto fuzz = rng.random_double(0, 0.5);
                    ecs.addComponent(sphere, geom::Primitive{ geom::Sphere{.center = center, .radius = 0.2 } });
                    ecs.addComponent(sphere, render::Material{
                        .albedo = textures.add(render::SolidTexture(albedo)),
                        .metallic = 1.,
                        .fuzz = fuzz
                        });
                    ecs.addComponent(sphere, geom::Bounds{});
                    ecs.addComponent(sphere, geom::makeTransform({0.,0.,0.},0.,0.,0.));
                }
                else {
                    // glass
                    ecs.addComponent(sphere, geom::Primitive{ geom::Sphere{.center = center, .radius = 0.2 } });
                    ecs.addComponent(sphere, render::Material{ .dielectric = 1., .refraction_index = 1.5 });
                    ecs.addComponent(sphere, geom::Bounds{});
                    ecs.addComponent(sphere, geom::makeTransform({0.,0.,0.},0.,0.,0.));
                }
            }
        }
    }

    const int channels = 3; // RGB

    render::Camera cam({
        .image_width = 1200,
        .lookfrom{ 13., 2., 3. },
        .lookat{ 0., 0., 0. },
        .defocus_angle = .6,
        .background_color{0.70, 0.80, 1.00}
        });

    // TODO: implement view cache invalidation, probably via registration in the ecs
    View<geom::Primitive, geom::Transform, geom::Bounds> bounds_view{
            ecs.getComponentArray<geom::Primitive>(),
            ecs.getComponentArray<geom::Transform>(),
            ecs.getComponentArray<geom::Bounds>()
    };
    View<geom::Bounds> bvh_view{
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

    ecs.registerComponent<geom::Primitive>();
    ecs.registerComponent<render::Material>();
    ecs.registerComponent<geom::Bounds>();
    ecs.registerComponent<geom::Transform>();

    auto& renderSystem = ecs.registerSystem<render::RenderSystem>();
    auto& boundsSystem = ecs.registerSystem<geom::BoundsUpdateSystem>();
    auto& bvhSystem = ecs.registerSystem<geom::BVHSystem>();
    EntityManager entityManager;

    render::TextureManager textures;
    render::TextureID green = textures.add(render::SolidTexture{ .albedo{.2,.3,.1} });
    render::TextureID white = textures.add(render::SolidTexture{ .albedo{.9,.9,.9} });
    render::TextureID checkered = textures.add(render::CheckerTexture{ .scale_inv = 3.125,.even = green,.odd = white });

    const Entity firstSphere = ecs.createEntity();
    ecs.addComponent(firstSphere, geom::Primitive{ geom::Sphere{.center{0., -10., 0.}, .radius = 10. } });
    ecs.addComponent(firstSphere, render::Material{ .albedo = checkered });
    ecs.addComponent(firstSphere, geom::Bounds{});
    ecs.addComponent(firstSphere, geom::makeTransform({0.,0.,0.},0.,0.,0.));

    const Entity secondSphere = ecs.createEntity();
    ecs.addComponent(secondSphere, geom::Primitive{ geom::Sphere{.center{0., 10., 0.}, .radius = 10. } });
    ecs.addComponent(secondSphere, render::Material{ .albedo = checkered });
    ecs.addComponent(secondSphere, geom::Bounds{});
    ecs.addComponent(secondSphere, geom::makeTransform({0.,0.,0.},0.,0.,0.));


    const int channels = 3; // RGB

    render::Camera cam({
        .image_width = 400,
        .samples_per_pixel = 100,
        .max_depth = 50,
        .lookfrom{ 13., 2., 3. },
        .lookat{ 0., 0., 0. },
        .background_color{0.70, 0.80, 1.00}
        });

    // TODO: implement view cache invalidation, probably via registration in the ecs
    View<geom::Primitive, geom::Transform, geom::Bounds> bounds_view{
            ecs.getComponentArray<geom::Primitive>(),
            ecs.getComponentArray<geom::Transform>(),
            ecs.getComponentArray<geom::Bounds>()
    };
    View<geom::Bounds> bvh_view{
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

    ecs.registerComponent<geom::Primitive>();
    ecs.registerComponent<render::Material>();
    ecs.registerComponent<geom::Bounds>();
    ecs.registerComponent<geom::Transform>();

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
    ecs.addComponent(firstSphere, geom::Primitive{ geom::Sphere{.center{0., 0., 0.}, .radius = 2. } });
    ecs.addComponent(firstSphere, render::Material{ .albedo = earth_tex });
    ecs.addComponent(firstSphere, geom::Bounds{});
    ecs.addComponent(firstSphere, geom::makeTransform({0.,0.,0.},0.,0.,0.));

    const int channels = 3; // RGB

    render::Camera cam({
        .image_width = 400,
        .samples_per_pixel = 100,
        .max_depth = 50,
        .lookfrom{ 0., 0., 12. },
        .lookat{ 0., 0., 0. },
        .background_color{0.70, 0.80, 1.00}
        });

    // TODO: implement view cache invalidation, probably via registration in the ecs
    View<geom::Primitive, geom::Transform, geom::Bounds> bounds_view{
            ecs.getComponentArray<geom::Primitive>(),
            ecs.getComponentArray<geom::Transform>(),
            ecs.getComponentArray<geom::Bounds>()
    };
    View<geom::Bounds> bvh_view{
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

    ecs.registerComponent<geom::Primitive>();
    ecs.registerComponent<render::Material>();
    ecs.registerComponent<geom::Bounds>();
    ecs.registerComponent<geom::Transform>();

    auto& renderSystem = ecs.registerSystem<render::RenderSystem>();
    auto& boundsSystem = ecs.registerSystem<geom::BoundsUpdateSystem>();
    auto& bvhSystem = ecs.registerSystem<geom::BVHSystem>();
    EntityManager entityManager;

    render::TextureManager textures;

    render::TextureID perlin_tex = textures.add(render::NoiseTexture{ .noise_gen = algorithm::Perlin(rng), .scale = 4 });

    const Entity firstSphere = ecs.createEntity();
    ecs.addComponent(firstSphere, geom::Primitive{ geom::Sphere{.center{0., -1000., 0.}, .radius = 1000. } });
    ecs.addComponent(firstSphere, render::Material{ .albedo = perlin_tex });
    ecs.addComponent(firstSphere, geom::Bounds{});
    ecs.addComponent(firstSphere, geom::makeTransform({0.,0.,0.},0.,0.,0.));

    const Entity secondSphere = ecs.createEntity();
    ecs.addComponent(secondSphere, geom::Primitive{ geom::Sphere{.center{0., 2., 0.}, .radius = 2. } });
    ecs.addComponent(secondSphere, render::Material{ .albedo = perlin_tex });
    ecs.addComponent(secondSphere, geom::Bounds{});
    ecs.addComponent(secondSphere, geom::makeTransform({0.,0.,0.},0.,0.,0.));

    const int channels = 3; // RGB

    render::Camera cam({
        .image_width = 400,
        .samples_per_pixel = 100,
        .max_depth = 50,
        .lookfrom{ 13., 2., 3. },
        .lookat{ 0., 0., 0. },
        .background_color{0.70, 0.80, 1.00}
        });

    // TODO: implement view cache invalidation, probably via registration in the ecs
    View<geom::Primitive, geom::Transform, geom::Bounds> bounds_view{
            ecs.getComponentArray<geom::Primitive>(),
            ecs.getComponentArray<geom::Transform>(),
            ecs.getComponentArray<geom::Bounds>()
    };

    View<geom::Bounds> bvh_view{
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


int quads() {
    ECS ecs;

    RNG rng = RNG(3);

    ecs.registerComponent<geom::Primitive>();
    ecs.registerComponent<render::Material>();
    ecs.registerComponent<geom::Bounds>();
    ecs.registerComponent<geom::Transform>();

    auto& renderSystem = ecs.registerSystem<render::RenderSystem>();
    auto& boundsSystem = ecs.registerSystem<geom::BoundsUpdateSystem >();
    auto& bvhSystem = ecs.registerSystem<geom::BVHSystem>();
    EntityManager entityManager;

    render::TextureManager textures;

    render::TextureID red = textures.add(render::SolidTexture{ .albedo{1.0, 0.2, 0.2} });
    render::TextureID green = textures.add(render::SolidTexture{ .albedo{0.2, 1.0, 0.2} });
    render::TextureID blue = textures.add(render::SolidTexture{ .albedo{0.2, 0.2, 1.0} });
    render::TextureID orange = textures.add(render::SolidTexture{ .albedo{1.0, 0.5, 0.0} });
    render::TextureID teal = textures.add(render::SolidTexture{ .albedo{0.2, 0.8, 0.8} });

    const Entity left_red = ecs.createEntity();
    ecs.addComponent(left_red, geom::Primitive{ geom::makeQuad({-3,-2, 5}, {0, 0,-4}, {0, 4, 0}) });
    ecs.addComponent(left_red, render::Material{ .albedo = red });
    ecs.addComponent(left_red, geom::Bounds{});
    ecs.addComponent(left_red, geom::makeTransform({0.,0.,0.},0.,0.,0.));

    const Entity back_green = ecs.createEntity();
    ecs.addComponent(back_green, geom::Primitive{ geom::makeQuad({-2,-2, 0}, {4, 0, 0}, {0, 4, 0}) });
    ecs.addComponent(back_green, render::Material{ .albedo = green });
    ecs.addComponent(back_green, geom::Bounds{});
    ecs.addComponent(back_green, geom::makeTransform({0.,0.,0.},0.,0.,0.));

    const Entity right_blue = ecs.createEntity();
    ecs.addComponent(right_blue, geom::Primitive{ geom::makeQuad({3,-2, 1}, {0, 0, 4}, {0, 4, 0}) });
    ecs.addComponent(right_blue, render::Material{ .albedo = blue });
    ecs.addComponent(right_blue, geom::Bounds{});
    ecs.addComponent(right_blue, geom::makeTransform({0.,0.,0.},0.,0.,0.));

    const Entity upper_orange = ecs.createEntity();
    ecs.addComponent(upper_orange, geom::Primitive{ geom::makeQuad({-2,3, 1}, {4, 0, 0}, {0, 0, 4}) });
    ecs.addComponent(upper_orange, render::Material{ .albedo = orange });
    ecs.addComponent(upper_orange, geom::Bounds{});
    ecs.addComponent(upper_orange, geom::makeTransform({0.,0.,0.},0.,0.,0.));

    const Entity lower_teal = ecs.createEntity();
    ecs.addComponent(lower_teal, geom::Primitive{ geom::makeQuad({-2,-3, 5}, {4, 0, 0},{0, 0, -4}) });
    ecs.addComponent(lower_teal, render::Material{ .albedo = teal });
    ecs.addComponent(lower_teal, geom::Bounds{});
    ecs.addComponent(lower_teal, geom::makeTransform({0.,0.,0.},0.,0.,0.));

    const int channels = 3; // RGB

    render::Camera cam({
        .image_width = 400,
        .samples_per_pixel = 100,
        .max_depth = 50,
        .lookfrom{ 0,0,9},
        .lookat{ 0., 0., 0. },
        .vfov{80},
        .background_color{0.70, 0.80, 1.00}
        });

    // TODO: implement view cache invalidation, probably via registration in the ecs
    View<geom::Primitive, geom::Transform, geom::Bounds> bounds_view{
            ecs.getComponentArray<geom::Primitive>(),
            ecs.getComponentArray<geom::Transform>(),
            ecs.getComponentArray<geom::Bounds>()
    };

    View<geom::Bounds> bvh_view{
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


int simple_light() {
    ECS ecs;

    RNG rng = RNG(3);

    ecs.registerComponent<geom::Primitive>();
    ecs.registerComponent<render::Material>();
    ecs.registerComponent<geom::Bounds>();
    ecs.registerComponent<geom::Transform>();

    auto& renderSystem = ecs.registerSystem<render::RenderSystem>();
    auto& boundsSystem = ecs.registerSystem<geom::BoundsUpdateSystem >();
    auto& bvhSystem = ecs.registerSystem<geom::BVHSystem>();
    EntityManager entityManager;

    render::TextureManager textures;

    render::TextureID perlin_tex = textures.add(render::NoiseTexture{ .noise_gen = algorithm::Perlin(rng), .scale = 4 });
    render::TextureID emissive = textures.add(render::SolidTexture{ .albedo{4.,4.,4.} });

    const Entity firstSphere = ecs.createEntity();
    ecs.addComponent(firstSphere, geom::Primitive{ geom::Sphere{.center{0., -1000., 0.}, .radius = 1000. } });
    ecs.addComponent(firstSphere, render::Material{ .albedo = perlin_tex });
    ecs.addComponent(firstSphere, geom::Bounds{});
    ecs.addComponent(firstSphere, geom::makeTransform({0.,0.,0.},0.,0.,0.));

    const Entity secondSphere = ecs.createEntity();
    ecs.addComponent(secondSphere, geom::Primitive{ geom::Sphere{.center{0., 2., 0.}, .radius = 2. } });
    ecs.addComponent(secondSphere, render::Material{ .albedo = perlin_tex });
    ecs.addComponent(secondSphere, geom::Bounds{});
    ecs.addComponent(secondSphere, geom::makeTransform({0.,0.,0.},0.,0.,0.));

    const Entity light = ecs.createEntity();
    ecs.addComponent(light, geom::Primitive{ geom::makeQuad({3.,1.,-2.},{2.,0.,0.},{0.,2.,0.}) });
    ecs.addComponent(light, render::Material{ .albedo = emissive,  .is_emissive = true });
    ecs.addComponent(light, geom::Bounds{});
    ecs.addComponent(light, geom::makeTransform({0.,0.,0.},0.,0.,0.));

    const Entity lightSphere = ecs.createEntity();
    ecs.addComponent(lightSphere, geom::Primitive{ geom::Sphere{.center{0., 7., 0.}, .radius = 2. } });
    ecs.addComponent(lightSphere, render::Material{ .albedo = emissive, .is_emissive = true });
    ecs.addComponent(lightSphere, geom::Bounds{});
    ecs.addComponent(lightSphere, geom::makeTransform({0.,0.,0.},0.,0.,0.));

    const int channels = 3; // RGB

    render::Camera cam({
        .image_width = 400,
        .samples_per_pixel = 100,
        .max_depth = 50,
        .lookfrom{26,3,6},
        .lookat{ 0,2,0 },
        .vfov{20}
        });

    // TODO: implement view cache invalidation, probably via registration in the ecs
    View<geom::Primitive, geom::Transform, geom::Bounds> bounds_view{
            ecs.getComponentArray<geom::Primitive>(),
            ecs.getComponentArray<geom::Transform>(),
            ecs.getComponentArray<geom::Bounds>()
    };

    View<geom::Bounds> bvh_view{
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



void make_cube(ECS& ecs, const point3& a, const point3& b, const render::Material& material) {
    auto min = point3(std::fmin(a.x, b.x), std::fmin(a.y, b.y), std::fmin(a.z, b.z));
    auto max = point3(std::fmax(a.x, b.x), std::fmax(a.y, b.y), std::fmax(a.z, b.z));

    auto dx = vec3(max.x - min.x, 0, 0);
    auto dy = vec3(0, max.y - min.y, 0);
    auto dz = vec3(0, 0, max.z - min.z);

    std::array<geom::Primitive, 6> quads{ {
        geom::Primitive{geom::makeQuad(point3(min.x, min.y, max.z), dx, dy)}, // front
        geom::Primitive{geom::makeQuad(point3(max.x, min.y, max.z), -dz, dy)}, // right
        geom::Primitive{geom::makeQuad(point3(max.x, min.y, min.z), -dx, dy)}, // back
        geom::Primitive{geom::makeQuad(point3(min.x, min.y, min.z), dz, dy)}, // left
        geom::Primitive{geom::makeQuad(point3(min.x, max.y, max.z), dx, -dz)}, // top
        geom::Primitive{geom::makeQuad(point3(min.x, min.y, min.z), dx, dz)}, // bottom 
    } };

    for (const auto& quad : quads) {
        const Entity ent = ecs.createEntity();
        ecs.addComponent(ent, quad);
        ecs.addComponent(ent, material);
        ecs.addComponent(ent, geom::Bounds{});
        ecs.addComponent(ent, geom::makeTransform({0.,0.,0.},0.,0.,0.));
    }
}

int cornell_box() {
    ECS ecs;

    RNG rng = RNG(3);

    ecs.registerComponent<geom::Primitive>();
    ecs.registerComponent<render::Material>();
    ecs.registerComponent<geom::Bounds>();
    ecs.registerComponent<geom::Transform>();

    auto& renderSystem = ecs.registerSystem<render::RenderSystem>();
    auto& boundsSystem = ecs.registerSystem<geom::BoundsUpdateSystem >();
    auto& bvhSystem = ecs.registerSystem<geom::BVHSystem>();
    EntityManager entityManager;

    render::TextureManager textures;

    render::TextureID red = textures.add(render::SolidTexture{ .albedo{.65, .05, .05} });
    render::TextureID white = textures.add(render::SolidTexture{ .albedo{.73, .73, .73} });
    render::TextureID green = textures.add(render::SolidTexture{ .albedo{.12, .45, .15} });
    render::TextureID light = textures.add(render::SolidTexture{ .albedo{15., 15., 15.} });

    const Entity quad1 = ecs.createEntity();
    ecs.addComponent(quad1, geom::Primitive{ geom::makeQuad({555, 0, 0},{0, 555, 0},{0, 0, 555}) });
    ecs.addComponent(quad1, render::Material{ .albedo = green });
    ecs.addComponent(quad1, geom::Bounds{});
    ecs.addComponent(quad1, geom::makeTransform({0.,0.,0.},0.,0.,0.));

    const Entity quad2 = ecs.createEntity();
    ecs.addComponent(quad2, geom::Primitive{ geom::makeQuad({0, 0, 0},{0, 555, 0},{0, 0, 555}) });
    ecs.addComponent(quad2, render::Material{ .albedo = red });
    ecs.addComponent(quad2, geom::Bounds{});
    ecs.addComponent(quad2, geom::makeTransform({0.,0.,0.},0.,0.,0.));

    const Entity quad3 = ecs.createEntity();
    ecs.addComponent(quad3, geom::Primitive{ geom::makeQuad({343, 554, 332},{-130, 0, 0},{0, 0, -105}) });
    ecs.addComponent(quad3, render::Material{ .albedo = light, .is_emissive = true });
    ecs.addComponent(quad3, geom::Bounds{});
    ecs.addComponent(quad3, geom::makeTransform({0.,0.,0.},0.,0.,0.));



    const Entity quad4 = ecs.createEntity();
    ecs.addComponent(quad4, geom::Primitive{ geom::makeQuad({0, 0, 0},{555, 0, 0},{0, 0, 555}) });
    ecs.addComponent(quad4, render::Material{ .albedo = white });
    ecs.addComponent(quad4, geom::Bounds{});
    ecs.addComponent(quad4, geom::makeTransform({0.,0.,0.},0.,0.,0.));



    const Entity quad5 = ecs.createEntity();
    ecs.addComponent(quad5, geom::Primitive{ geom::makeQuad({555, 555, 555},{-555, 0, 0},{0, 0, -555}) });
    ecs.addComponent(quad5, render::Material{ .albedo = white });
    ecs.addComponent(quad5, geom::Bounds{});
    ecs.addComponent(quad5, geom::makeTransform({0.,0.,0.},0.,0.,0.));



    const Entity quad6 = ecs.createEntity();
    ecs.addComponent(quad6, geom::Primitive{ geom::makeQuad({0, 0, 555},{555, 0, 0},{0, 555, 0}) });
    ecs.addComponent(quad6, render::Material{ .albedo = white });
    ecs.addComponent(quad6, geom::Bounds{});
    ecs.addComponent(quad6, geom::makeTransform({0.,0.,0.},0.,0.,0.));




    const Entity cube1 = ecs.createEntity();
    ecs.addComponent(cube1, geom::Primitive{ geom::makeCube({130, 0, 65},{295, 165, 230}) });
    ecs.addComponent(cube1, render::Material{ .albedo = white });
    ecs.addComponent(cube1, geom::Bounds{});
    ecs.addComponent(cube1, geom::makeTransform({0.,0.,0.},0.,0.,0.));


    const Entity cube2 = ecs.createEntity();
    ecs.addComponent(cube2, geom::Primitive{ geom::makeCube({265, 0, 295},{430, 330, 460}) });
    ecs.addComponent(cube2, render::Material{ .albedo = white });
    ecs.addComponent(cube2, geom::Bounds{});
    ecs.addComponent(cube2, geom::makeTransform({0.,0.,0.},0.,0.,0.));


    // make_cube(ecs,{130, 0, 65},{295, 165, 230},render::Material{ .albedo = white });
    // make_cube(ecs,{265, 0, 295},{430, 330, 460},render::Material{ .albedo = white });


    const int channels = 3; // RGB

    render::Camera cam({
        .image_width = 600,
        .samples_per_pixel = 200,
        .max_depth = 50,
        .lookfrom{278, 278, -800},
        .lookat{ 278, 278, 0 },
        .aspect_ratio = 1.,
        .vfov{40}
        });

    // TODO: implement view cache invalidation, probably via registration in the ecs
    View<geom::Primitive, geom::Transform, geom::Bounds> bounds_view{
            ecs.getComponentArray<geom::Primitive>(),
            ecs.getComponentArray<geom::Transform>(),
            ecs.getComponentArray<geom::Bounds>()
    };

    View<geom::Bounds> bvh_view{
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
    switch (7) {
    case 1: return bouncing_spheres();
    case 2: return checkered_spheres();
    case 3: return earth();
    case 4: return perlin_spheres();
    case 5: return quads();
    case 6: return simple_light();
    case 7: return cornell_box();
    }
}