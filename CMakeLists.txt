cmake_minimum_required(VERSION 3.20)

project(
    FluxGateway
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(FLUX_BUILD_TESTS "Build FluxGateway tests" ON)
option(FLUX_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

find_package(Threads REQUIRED)

add_library(flux_core INTERFACE)
target_include_directories(flux_core INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(flux_core INTERFACE Threads::Threads)

function(flux_apply_warnings target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4)
    else()
        target_compile_options(${target_name} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wconversion
            -Wsign-conversion
        )
        if(FLUX_WARNINGS_AS_ERRORS)
            target_compile_options(${target_name} PRIVATE -Werror)
        endif()
    endif()
endfunction()

add_executable(fluxgateway
    apps/gateway/main.cpp
)
target_link_libraries(fluxgateway PRIVATE flux_core)
flux_apply_warnings(fluxgateway)

add_executable(flux_control_plane
    apps/control-plane/main.cpp
)
target_link_libraries(flux_control_plane PRIVATE flux_core)
flux_apply_warnings(flux_control_plane)

add_executable(fluxctl
    apps/fluxctl/main.cpp
)
target_link_libraries(fluxctl PRIVATE flux_core)
flux_apply_warnings(fluxctl)

if(FLUX_BUILD_TESTS)
    enable_testing()

    add_executable(flux_smoke_test
        tests/unit/smokeTest.cpp
    )
    target_link_libraries(flux_smoke_test PRIVATE flux_core)
    flux_apply_warnings(flux_smoke_test)

    add_test(NAME SmokeTest COMMAND flux_smoke_test)
endif()
