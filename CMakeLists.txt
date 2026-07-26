cmake_minimum_required(VERSION 3.10)

project(libcassette
        VERSION 1.0.0
        DESCRIPTION "ANSI C90 tape I/O library for the IBM PC 5150 cassette port"
        LANGUAGES C)

# Open Watcom memory model. The library, the tests and the examples
# must all use the same one: the linker rejects a mixture, and the
# failure is an undefined _big_code_ / _small_code_ reference rather
# than anything that names the real cause. Releases ship all five.
#
# Valid values are the five Open Watcom models: s(mall), m(edium),
# c(ompact), l(arge), h(uge). The default is "c".
#
# This is a build option, not part of the library interface. It exists so
# that Open Watcom compatibility can be verified across every model; it
# does not change the tape_* API, the contents of <tape.h>, or the
# behaviour of any function. A consumer selects the model that matches
# the program linking against tape.lib, and nothing else follows from it.
set(TAPE_MEMORY_MODEL "c" CACHE STRING
    "Open Watcom memory model: s(mall), m(edium), c(ompact), l(arge), h(uge)")
set_property(CACHE TAPE_MEMORY_MODEL PROPERTY STRINGS s m c l h)
if(NOT TAPE_MEMORY_MODEL MATCHES "^[smclh]$")
    message(FATAL_ERROR
            "TAPE_MEMORY_MODEL must be one of: s m c l h")
endif()
set(TAPE_MODEL_FLAG "-m${TAPE_MEMORY_MODEL}")

# ANSI C Standard
set(CMAKE_C_STANDARD 90)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(tape STATIC
        src/tape.c
        include/tape.h
        src/internal.h
        src/drivers/ibm5150.c
        src/drivers/file.c
)

target_include_directories(tape
        PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
        PRIVATE
        src
)

# Specific compiler options
target_compile_options(tape PRIVATE
        -bt=dos      # Target DOS
        ${TAPE_MODEL_FLAG}  # Memory model, see TAPE_MEMORY_MODEL above
        -0           # Intel 8086/8088 code
        -ox          # Max optimization
        -j           # Signed chars
        -wx          # Warning level maximum
        -we          # Treat warnings as errors
        -za          # ANSI C compliance
        -d0          # No debugging information
)

# Test suite
enable_testing()
add_subdirectory(tests)

# Usage examples
add_subdirectory(examples)
