cmake_minimum_required(VERSION 4.3.1)
project(blotchpaper)

add_subdirectory("vendor/SDL")

add_executable(blotchpaper)
target_include_directories(blotchpaper PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/vendor/SDL/include")

# TODO: gather source files in more organized way.

target_sources(blotchpaper PRIVATE src/main.cpp src/standard.hpp src/standard.cpp src/graphics.hpp src/graphics.cpp)
target_precompile_headers(blotchpaper PRIVATE src/precompiled_header.hpp)
target_link_libraries(blotchpaper PRIVATE SDL3-shared)

target_compile_features(blotchpaper PRIVATE cxx_std_20)

if(MSVC)
    target_compile_options(blotchpaper PRIVATE /W4 /permissive- /EHs-c- /D_HAS_EXCEPTIONS=0 /GR-)
else()
    target_compile_options(blotchpaper PRIVATE -Wall -Wextra -Wpedantic -fno-exceptions -fno-rtti)
endif()

if(WIN32 AND TARGET SDL3::SDL3-shared)
    add_custom_command(TARGET blotchpaper POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:SDL3::SDL3-shared>"
            "$<TARGET_FILE_DIR:blotchpaper>"
    )
endif()
