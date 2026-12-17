cmake_minimum_required(VERSION 3.31)

project(untitled1)

set(CMAKE_CXX_STANDARD 23)

include(FetchContent)


set(HWY_ENABLE_TESTS OFF CACHE BOOL "" FORCE)
set(HWY_ENABLE_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
        highway
        GIT_REPOSITORY "https://github.com/google/highway"
        GIT_TAG "1.4.0"
        GIT_SHALLOW TRUE
)


FetchContent_MakeAvailable(highway)



add_executable(untitled1 main.cpp
        Timer.h
        Timer.cpp
)



#target_link_libraries(untitled1 PRIVATE hwy)
target_compile_options(untitled1 PRIVATE -O3 -march=native)
# this optimizes for for my specific computer, avx 512 will give even better performance than mine(AVX 2)
# so we can build multiple versions of hot loop and pick at runtime or use google highway or xsimd library so clang will automatically generate variations