# Test suite for libcassette
# Tests compile ONLY for MS-DOS target with 8.3 naming convention

# Tests use file driver (works on DOS without hardware BIOS)
# Executable names follow 8.3 convention:
# TVER.EXE     - Version tests
# TOPEN.EXE    - Open/close tests
# TRW.EXE      - Read/write tests
# TERR.EXE     - Error handling tests
# TEOF.EXE     - EOF detection tests

# TVER.EXE - Version tests
add_executable(TVER test_version.c test_common.c)
target_link_libraries(TVER tape)
target_include_directories(TVER PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)
target_compile_options(TVER PRIVATE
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

# TOPEN.EXE - Open/close tests
add_executable(TOPEN test_open_close.c test_common.c)
target_link_libraries(TOPEN tape)
target_include_directories(TOPEN PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)
target_compile_options(TOPEN PRIVATE
    -bt=dos ${TAPE_MODEL_FLAG} -0 -ox -j -wx -we -za -d0
)

# TRW.EXE - Read/write tests
add_executable(TRW test_read_write.c test_common.c)
target_link_libraries(TRW tape)
target_include_directories(TRW PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)
target_compile_options(TRW PRIVATE
    -bt=dos ${TAPE_MODEL_FLAG} -0 -ox -j -wx -we -za -d0
)

# TERR.EXE - Error handling tests
add_executable(TERR test_error_handling.c test_common.c)
target_link_libraries(TERR tape)
target_include_directories(TERR PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)
target_compile_options(TERR PRIVATE
    -bt=dos ${TAPE_MODEL_FLAG} -0 -ox -j -wx -we -za -d0
)

# TEOF.EXE - EOF detection tests
add_executable(TEOF test_eof_detection.c test_common.c)
target_link_libraries(TEOF tape)
target_include_directories(TEOF PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)
target_compile_options(TEOF PRIVATE
    -bt=dos ${TAPE_MODEL_FLAG} -0 -ox -j -wx -we -za -d0
)

# Add tests to CTest
enable_testing()
add_test(NAME version COMMAND TVER)
add_test(NAME open_close COMMAND TOPEN)
add_test(NAME read_write COMMAND TRW)
add_test(NAME error_handling COMMAND TERR)
add_test(NAME eof_detection COMMAND TEOF)

