cmake_minimum_required(VERSION 3.20)
project(
    qemu-gipsim-trace
    LANGUAGES CXX
    VERSION 1.0.0
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(gipsim_tracer_plugin MODULE
    src/plugin.cpp

    # Instruction semantics and private decode tables.
    src/decoder/x86_64/decoder.cpp
    src/decoder/aarch64/decoder.cpp
    src/decoder/rv64gc/decoder.cpp

    # ISA capture: lifecycle, registers, memory, retirement and callbacks.
    src/tracer/x86_64/session.cpp
    src/tracer/x86_64/registers.cpp
    src/tracer/x86_64/memory.cpp
    src/tracer/x86_64/retirement.cpp
    src/tracer/x86_64/tracer.cpp
    src/tracer/aarch64/session.cpp
    src/tracer/aarch64/registers.cpp
    src/tracer/aarch64/memory.cpp
    src/tracer/aarch64/retirement.cpp
    src/tracer/aarch64/tracer.cpp
    src/tracer/rv64gc/session.cpp
    src/tracer/rv64gc/registers.cpp
    src/tracer/rv64gc/memory.cpp
    src/tracer/rv64gc/retirement.cpp
    src/tracer/rv64gc/tracer.cpp)

target_include_directories(gipsim_tracer_plugin PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include")

set_target_properties(gipsim_tracer_plugin PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "gipsim-trace")
