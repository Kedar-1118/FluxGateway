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
option(FLUX_BUILD_BENCHMARKS "Build FluxGateway benchmarks" ON)
option(FLUX_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

find_package(Threads REQUIRED)

add_library(flux_core STATIC
    src/core/buffer.cpp
    src/core/threadPool.cpp
    src/core/timerQueue.cpp
    src/network/socket.cpp
    src/network/epollPoller.cpp
    src/network/eventLoop.cpp
    src/network/connection.cpp
    src/network/tcpServer.cpp
)
target_include_directories(flux_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(flux_core PUBLIC Threads::Threads)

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

flux_apply_warnings(flux_core)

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

if(FLUX_BUILD_BENCHMARKS)
    add_executable(bench_sequential_echo
        benchmarks/baselines/sequentialEchoServer.cpp
    )
    target_link_libraries(bench_sequential_echo PRIVATE flux_core)
    flux_apply_warnings(bench_sequential_echo)

    add_executable(bench_thread_per_conn
        benchmarks/baselines/threadPerConnectionServer.cpp
    )
    target_link_libraries(bench_thread_per_conn PRIVATE flux_core)
    flux_apply_warnings(bench_thread_per_conn)

    add_executable(bench_thread_pool_echo
        benchmarks/baselines/threadPoolEchoServer.cpp
    )
    target_link_libraries(bench_thread_pool_echo PRIVATE flux_core)
    flux_apply_warnings(bench_thread_pool_echo)
endif()

if(FLUX_BUILD_TESTS)
    enable_testing()

    set(FLUX_UNIT_TESTS
        smokeTest:tests/unit/smokeTest.cpp
        fileDescriptorTest:tests/unit/fileDescriptorTest.cpp
        bufferTest:tests/unit/bufferTest.cpp
        threadPoolTest:tests/unit/threadPoolTest.cpp
        timerQueueTest:tests/unit/timerQueueTest.cpp
        tcpServerEchoTest:tests/integration/tcpServerEchoTest.cpp
    )

    foreach(entry ${FLUX_UNIT_TESTS})
        string(REPLACE ":" ";" parts ${entry})
        list(GET parts 0 test_name)
        list(GET parts 1 test_src)

        add_executable(${test_name} ${test_src})
        target_link_libraries(${test_name} PRIVATE flux_core)
        flux_apply_warnings(${test_name})
        add_test(NAME ${test_name} COMMAND ${test_name})
    endforeach()
endif()
