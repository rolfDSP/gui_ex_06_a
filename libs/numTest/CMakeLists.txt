cmake_minimum_required(VERSION 3.28)
project(numTest VERSION 1.0.0 LANGUAGES CXX)

# Builds standalone (see CMakePresets.json) or as part of the main project
# via add_subdirectory(libs/numTest). All paths are therefore relative to
# CMAKE_CURRENT_SOURCE_DIR, not CMAKE_SOURCE_DIR.

# --- Static library ----------------------------------------------------------
add_library(numTest STATIC
    private/src/numTest.cpp
    public/inc/numTest.hpp
)

target_compile_features(numTest PUBLIC cxx_std_20)
set_target_properties(numTest PROPERTIES CXX_EXTENSIONS OFF)

# Public headers: targets linking numTest get this include path automatically
target_include_directories(numTest PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/public/inc)

# --- Output directory --------------------------------------------------------
# Put the built library into <numTest>/lib/<platform>
#   Linux   -> lib/linux
#   Windows -> lib/windows  (native Windows build or MinGW cross-compile)
if (WIN32)
    set(NUMTEST_PLATFORM windows)
elseif (APPLE)
    set(NUMTEST_PLATFORM macos)
else ()
    set(NUMTEST_PLATFORM linux)
endif ()
set(NUMTEST_OUTPUT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/lib/${NUMTEST_PLATFORM})

# Debug builds get a "d" suffix (libnumTestd.a), so that debug and release
# libraries can coexist in the same directory
set_target_properties(numTest PROPERTIES
    DEBUG_POSTFIX d
    ARCHIVE_OUTPUT_DIRECTORY         ${NUMTEST_OUTPUT_DIR}
    ARCHIVE_OUTPUT_DIRECTORY_DEBUG   ${NUMTEST_OUTPUT_DIR}
    ARCHIVE_OUTPUT_DIRECTORY_RELEASE ${NUMTEST_OUTPUT_DIR}
)
