cmake_minimum_required(VERSION 3.22)
project(shadowRPG C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Static MSVC runtime so builds run on other Windows PCs without extra redistributables
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# Download Raylib at one fixed version, same for everyone
include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(raylib)

function(shadowrpg_configure_target target)
    target_include_directories(${target} PRIVATE include)

    # Strict rules apply to OUR code only, not to Raylib
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Werror)
    endif()

    # Static link MinGW runtime so executables are standalone on any Windows PC
    if(MINGW)
        target_link_options(${target} PRIVATE -static -static-libgcc)
    endif()

    # Sanitizers on Unix/WSL GCC & Clang (MinGW GCC on Windows lacks libasan/libubsan)
    if(NOT WIN32 AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE
            $<$<CONFIG:Debug>:-g -fsanitize=address,undefined -fno-omit-frame-pointer>)
        target_link_options(${target} PRIVATE
            $<$<CONFIG:Debug>:-fsanitize=address,undefined>)
    elseif(WIN32 AND NOT MSVC)
        target_compile_options(${target} PRIVATE $<$<CONFIG:Debug>:-g>)
    endif()
endfunction()

# Pick up every .c file in src/ automatically (nobody edits this file to add code)
file(GLOB_RECURSE GAME_SRC CONFIGURE_DEPENDS src/*.c)
add_executable(game ${GAME_SRC})
target_link_libraries(game PRIVATE raylib)
if(UNIX)
    target_link_libraries(game PRIVATE m)
endif()
shadowrpg_configure_target(game)

# Headless generation + simulation test (no Raylib, no window)
enable_testing()
add_executable(test_worldgen tests/test_worldgen.c src/world/world.c)
if(UNIX)
    target_link_libraries(test_worldgen PRIVATE m)
endif()
shadowrpg_configure_target(test_worldgen)
add_test(NAME worldgen COMMAND test_worldgen)
