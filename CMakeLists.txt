# PX: a photo editor for fine-art landscape photography, in C++20 and Qt 6.
#
# Build from VS Code (CMake Tools), or by hand:
#     cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=<your Qt>/6.12.1/<macos|gcc_64>
#     cmake --build build && ctest --test-dir build
# The path to Qt is a property of the machine, not of PX, so it lives in VS Code's
# User settings (cmake.configureSettings), never in this repository.

cmake_minimum_required(VERSION 3.21)

# The oldest macOS that PX runs on: the oldest that Qt 6.12's own frameworks load on.
# Without this, the compiler marks PX as needing the macOS it was built on. It must be
# set before project(); other systems ignore it.
set(CMAKE_OSX_DEPLOYMENT_TARGET "14.4" CACHE STRING "Oldest macOS that PX runs on")

project(PX VERSION 0.1.0 LANGUAGES CXX)
if(APPLE)
    enable_language(OBJCXX)   # for the Objective-C++ files in src/platform/
endif()

# With no build type named, CMake compiles without optimisation, which makes a 45
# megapixel photo several times slower to open. PX builds optimised, with debugging
# information, unless asked otherwise (-DCMAKE_BUILD_TYPE=Debug).
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Debug, Release or RelWithDebInfo" FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# compile_commands.json, which clangd reads for code completion in VS Code.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# PX uses nothing newer than Qt 6.4, so older Linux distributions can build it too.
find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Widgets Test)
qt_standard_project_setup()   # turns on moc (see "Q_OBJECT" in the headers) and sets sensible defaults

# The two outside libraries PX uses; everything else is PX's own code or Qt.
#   LibRaw:       decodes Nikon NEF (and other raw) files.
#   Little CMS 2: ICC colour profiles, for the screen, for files and later for print.
# Their find modules are in cmake/.
list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)
find_package(LibRaw REQUIRED)
find_package(LCMS2 REQUIRED)

add_subdirectory(src)

enable_testing()
add_subdirectory(tests)
