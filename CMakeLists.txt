cmake_minimum_required(VERSION 3.24)
project(Pollolandia VERSION 0.0.1 LANGUAGES C CXX)

include(FetchContent)
set(SDL_SHARED ON CACHE BOOL "Build SDL shared library" FORCE)
set(SDL_STATIC OFF CACHE BOOL "Disable SDL static library" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "Disable SDL test library" FORCE)
set(SDL_TESTS OFF CACHE BOOL "Disable SDL tests" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "Disable SDL examples" FORCE)
FetchContent_Declare(SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-3.4.20
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(SDL3)

add_executable(Pollolandia_SDL_Test src/sdl_test.cpp)
target_compile_features(Pollolandia_SDL_Test PRIVATE cxx_std_20)
set_target_properties(Pollolandia_SDL_Test PROPERTIES CXX_EXTENSIONS OFF)
target_link_libraries(Pollolandia_SDL_Test PRIVATE SDL3::SDL3)
if(WIN32)
    add_custom_command(TARGET Pollolandia_SDL_Test POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3-shared>
            $<TARGET_FILE_DIR:Pollolandia_SDL_Test>
        VERBATIM)
endif()
