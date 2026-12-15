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

# S0-A: independent simulation core, native viewport and headless test.
add_library(pollo_sim STATIC src/sim.cpp)
target_include_directories(pollo_sim PUBLIC src)
target_compile_features(pollo_sim PUBLIC cxx_std_20)
set_target_properties(pollo_sim PROPERTIES CXX_EXTENSIONS OFF)
add_executable(Pollolandia_S0 src/s0_main.cpp)
target_link_libraries(Pollolandia_S0 PRIVATE pollo_sim SDL3::SDL3)
add_executable(Pollolandia_Headless src/headless.cpp)
target_link_libraries(Pollolandia_Headless PRIVATE pollo_sim)
if(WIN32)
    target_link_libraries(Pollolandia_S0 PRIVATE psapi)
    add_custom_command(TARGET Pollolandia_S0 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3-shared> $<TARGET_FILE_DIR:Pollolandia_S0>
        VERBATIM)
endif()
include(CTest)
if(BUILD_TESTING)
    add_executable(Pollolandia_SimTest tests/sim_test.cpp)
    target_link_libraries(Pollolandia_SimTest PRIVATE pollo_sim)
    add_test(NAME S0A_Core COMMAND Pollolandia_SimTest)
    add_test(NAME S0A_Headless COMMAND Pollolandia_Headless 18000)
endif()

# S0-B: native unit movement, deterministic core and regression tests.
target_sources(pollo_sim PRIVATE src/units.cpp)
if(BUILD_TESTING)
    add_executable(Pollolandia_UnitsTest tests/units_test.cpp)
    target_link_libraries(Pollolandia_UnitsTest PRIVATE pollo_sim)
    add_test(NAME S0B_Units COMMAND Pollolandia_UnitsTest)
endif()
