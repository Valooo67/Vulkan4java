cmake_minimum_required(VERSION 3.22.1)
project(Vulkan4java LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(ANDROID)
    if(NOT ANDROID_ABI STREQUAL "arm64-v8a")
        message(FATAL_ERROR "Vulkan4java currently targets Android arm64-v8a only; got ${ANDROID_ABI}")
    endif()
endif()

add_subdirectory(native)
