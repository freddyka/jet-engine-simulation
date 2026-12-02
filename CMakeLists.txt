cmake_minimum_required(VERSION 3.29)
project(JetSimulation LANGUAGES C CXX)

find_package(Vulkan 1.4 REQUIRED)

include(FetchContent)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "")
FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(glfw)

add_executable(JetSimulation main.cpp)
target_compile_features(JetSimulation PRIVATE cxx_std_20)
target_link_libraries(JetSimulation PRIVATE Vulkan::Vulkan glfw)