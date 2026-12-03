cmake_minimum_required(VERSION 3.31)
project(untitled1)

set(CMAKE_CXX_STANDARD 23)


add_executable(untitled1 main.cpp
        Timer.h
        Timer.cpp
)


target_compile_options(untitled1 PRIVATE -O3 -march=native)
# this optimizes for for my specific computer, avx 512 will give even better performance than mine(AVX 2)
# so we can build multiple versions of hot loop and pick at runtime or use google highway or xsimd library so clang will automatically generate variations