add_subdirectory("common")
add_subdirectory("ecs")
add_subdirectory("geometry")
add_subdirectory("image")
add_subdirectory("material")
add_subdirectory("render")
add_subdirectory("system")

target_sources(${PROJECT_NAME} PRIVATE main.cpp)