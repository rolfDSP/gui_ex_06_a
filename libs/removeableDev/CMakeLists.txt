cmake_minimum_required(VERSION 3.28)
project(removeableDev VERSION 1.0.0 LANGUAGES CXX)

# Builds standalone (see CMakePresets.json) or as part of the main project
# via add_subdirectory(libs/removeableDev). All paths are therefore relative to
# CMAKE_CURRENT_SOURCE_DIR, not CMAKE_SOURCE_DIR.

# --- Static library ----------------------------------------------------------
add_library(removeableDev STATIC
    private/src/removeableDev.cpp
    public/inc/removeableDev.hpp
)

# Platform specific device scan (RemoveableDev::scanDevices)
if (WIN32)
    target_sources(removeableDev PRIVATE private/src/scanDevices_windows.cpp)
else ()
    target_sources(removeableDev PRIVATE private/src/scanDevices_linux.cpp)
endif ()

target_compile_features(removeableDev PUBLIC cxx_std_20)
set_target_properties(removeableDev PROPERTIES CXX_EXTENSIONS OFF)

# Public headers: targets linking removeableDev get this include path automatically
target_include_directories(removeableDev PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/public/inc)

# std::thread: links pthread on Linux / winpthread on MinGW (posix thread model).
# PUBLIC, because the executable linking this static library needs it too.
set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)
target_link_libraries(removeableDev PUBLIC Threads::Threads)

# --- Output directory --------------------------------------------------------
# Put the built library into <removeableDev>/lib/<platform>
#   Linux   -> lib/linux
#   Windows -> lib/windows  (native Windows build or MinGW cross-compile)
if (WIN32)
    set(REMOVEABLEDEV_PLATFORM windows)
elseif (APPLE)
    set(REMOVEABLEDEV_PLATFORM macos)
else ()
    set(REMOVEABLEDEV_PLATFORM linux)
endif ()
set(REMOVEABLEDEV_OUTPUT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/lib/${REMOVEABLEDEV_PLATFORM})

# Debug builds get a "d" suffix (libremoveableDevd.a), so that debug and release
# libraries can coexist in the same directory
set_target_properties(removeableDev PROPERTIES
    DEBUG_POSTFIX d
    ARCHIVE_OUTPUT_DIRECTORY         ${REMOVEABLEDEV_OUTPUT_DIR}
    ARCHIVE_OUTPUT_DIRECTORY_DEBUG   ${REMOVEABLEDEV_OUTPUT_DIR}
    ARCHIVE_OUTPUT_DIRECTORY_RELEASE ${REMOVEABLEDEV_OUTPUT_DIR}
)
