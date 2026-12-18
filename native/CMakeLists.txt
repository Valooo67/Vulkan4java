cmake_minimum_required(VERSION 3.22)
project(Vulkan4java LANGUAGES C CXX)

add_library(Vulkan4java SHARED
    src/vulkan_bridge.cpp
    src/vulkan_commands.cpp
    src/native_memory.cpp
    src/android_native_window.cpp
    src/android_hardware_buffer.cpp
    generated/vk_struct_layouts.cpp
)

# Generated from the pinned Khronos vk.xml by generator/generate.py.
set(VK4J_GENERATED_COMMANDS ${CMAKE_CURRENT_SOURCE_DIR}/generated/vk_commands_jni.cpp)
if(EXISTS ${VK4J_GENERATED_COMMANDS})
    target_sources(Vulkan4java PRIVATE ${VK4J_GENERATED_COMMANDS})
else()
    message(FATAL_ERROR "Vulkan command JNI bindings are missing. Generate native/generated/vk_commands_jni.cpp before configuring Vulkan4java.")
endif()

target_compile_features(Vulkan4java PRIVATE cxx_std_17)
target_compile_definitions(Vulkan4java PRIVATE VK_USE_PLATFORM_ANDROID_KHR)
target_compile_options(Vulkan4java PRIVATE
    -Wall
    -Wextra
    -Werror=return-type
)

find_library(ANDROID_LOG_LIB log REQUIRED)
find_library(ANDROID_VULKAN_LIB vulkan REQUIRED)
find_library(ANDROID_NATIVE_LIB android REQUIRED)

target_link_libraries(Vulkan4java
    PRIVATE
    ${ANDROID_VULKAN_LIB}
    ${ANDROID_NATIVE_LIB}
    ${ANDROID_LOG_LIB}
)

target_include_directories(Vulkan4java PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
if(DEFINED VULKAN_HEADERS_DIR)
    target_include_directories(Vulkan4java BEFORE PRIVATE "${VULKAN_HEADERS_DIR}")
endif()
