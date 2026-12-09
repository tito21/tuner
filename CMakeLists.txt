cmake_minimum_required(VERSION 4.0)
project(poly_tuner C)
set(CMAKE_C_STANDARD 99)

# Adding Raylib
include(FetchContent)
set(FETCHCONTENT_QUIET FALSE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE) # don't build the supplied examples
set(BUILD_GAMES    OFF CACHE BOOL "" FORCE) # don't build the supplied example games
set(GLFW_BUILD_WAYLAND ON CACHE BOOL "" FORCE) # enable wayland on linux
set(GLFW_BUILD_X11 OFF CACHE BOOL "" FORCE) # disable x11 on linux (switch these settings around as you please)

# set(SUPPORT_MODULE_RAUDIO OFF CACHE BOOL "" FORCE)
# set(SUPPORT_MODULE_RMODELS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylib
    GIT_REPOSITORY "https://github.com/raysan5/raylib.git"
    GIT_TAG "master"
    GIT_PROGRESS TRUE
)

FetchContent_MakeAvailable(raylib)

# Adding our source files
file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/sources/*.c") # Define PROJECT_SOURCES as a list of all source files
set(PROJECT_INCLUDE "${CMAKE_CURRENT_LIST_DIR}/sources/") # Define PROJECT_INCLUDE to be the path to the include directory of the project

# Declaring our executable
add_executable(${PROJECT_NAME})
target_sources(${PROJECT_NAME} PRIVATE ${PROJECT_SOURCES})
target_include_directories(${PROJECT_NAME} PRIVATE ${PROJECT_INCLUDE})
target_link_libraries(${PROJECT_NAME} PRIVATE raylib)

# Add test/profile executable
add_executable(profile "${CMAKE_CURRENT_LIST_DIR}/tests/profile.c" "${CMAKE_CURRENT_LIST_DIR}/sources/pitchDetection.c" "${CMAKE_CURRENT_LIST_DIR}/sources/utils.c")
target_include_directories(profile PRIVATE ${PROJECT_INCLUDE})
target_link_libraries(profile PRIVATE raylib)


# Add test/fft_test executable
add_executable(fft_test "${CMAKE_CURRENT_LIST_DIR}/tests/fft.c" "${CMAKE_CURRENT_LIST_DIR}/sources/fft.c" "${CMAKE_CURRENT_LIST_DIR}/sources/utils.c")
target_include_directories(fft_test PRIVATE ${PROJECT_INCLUDE})


if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(BUILD_FLAGS "-O0 -g -fsanitize=address,undefined -fno-omit-frame-pointer")
elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
    set(BUILD_FLAGS "-O3")
else()
    set(BUILD_FLAGS "")
endif()


set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${BUILD_FLAGS}")
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${BUILD_FLAGS}")
set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} ${BUILD_FLAGS}")


# Setting ASSETS_PATH
target_compile_definitions(${PROJECT_NAME} PUBLIC ASSETS_PATH="${CMAKE_CURRENT_SOURCE_DIR}/assets/") # Set the asset path macro to the absolute path on the dev machine
#target_compile_definitions(${PROJECT_NAME} PUBLIC ASSETS_PATH="./assets/") # Set the asset path macro in release mode to a relative path that assumes the assets folder is in the same directory as the game executable
