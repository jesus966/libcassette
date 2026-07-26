cmake_minimum_required(VERSION 3.10)

project(libcassette_examples
        VERSION 1.0.0
        LANGUAGES C)

# ANSI C Standard
set(CMAKE_C_STANDARD 90)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(EXAMPLE_COMPILE_OPTIONS
        -bt=dos      # Target DOS
        ${TAPE_MODEL_FLAG}  # Memory model, set in the top-level CMakeLists
        -0           # Intel 8086/8088 code
        -ox          # Max optimization
        -j           # Signed chars
        -wx          # Warning level maximum
        -we          # Treat warnings as errors
        -za          # ANSI C compliance
        -d0          # No debugging information
)

macro(add_tape_example target_name)
    add_executable(${target_name} ${target_name}.c)
    target_link_libraries(${target_name} PRIVATE tape)

    # Remove underscores FIRST
    string(REPLACE "_" "" NAME_NO_UNDERSCORE "${target_name}")

    # Then convert to uppercase and truncate
    string(TOUPPER "${NAME_NO_UNDERSCORE}" NAME_UPPER)
    string(LENGTH "${NAME_UPPER}" NAME_LEN)
    if(NAME_LEN GREATER 8)
        string(SUBSTRING "${NAME_UPPER}" 0 8 TARGET_SHORT)
    else()
        set(TARGET_SHORT "${NAME_UPPER}")
    endif()

    set_target_properties(${target_name} PROPERTIES
            OUTPUT_NAME "${TARGET_SHORT}"
    )

    target_compile_options(${target_name} PRIVATE
            ${EXAMPLE_COMPILE_OPTIONS}
    )
endmacro()

# Basic examples
add_tape_example(tape_wrt)
add_tape_example(tape_read)
add_tape_example(motor)
