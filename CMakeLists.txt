cmake_minimum_required(VERSION 3.22)
project(cpprtw)

find_package(stb REQUIRED)
find_package(glm REQUIRED)
find_package(indicators REQUIRED)

add_executable(${PROJECT_NAME} src/main.cpp src/render_system.cpp src/rtw_stb_image_loader.cpp src/rtw_image.cpp)
target_include_directories(cpprtw PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(${PROJECT_NAME} PRIVATE stb::stb)
target_link_libraries(${PROJECT_NAME} PRIVATE glm::glm)
target_link_libraries(${PROJECT_NAME} PRIVATE indicators::indicators)
