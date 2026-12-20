# Finds LibRaw, which reads Nikon NEF and other raw files, and makes the target
# LibRaw::LibRaw. LibRaw ships no CMake file of its own, so this looks for its header
# and library where Homebrew (Mac), apt (Linux) and vcpkg (Windows) put them.
#
#   Mac:     brew install libraw
#   Linux:   sudo apt install libraw-dev
#   Windows: vcpkg install libraw

find_path(LibRaw_INCLUDE_DIR libraw/libraw.h
          HINTS /opt/homebrew/opt/libraw/include /usr/local/opt/libraw/include)
# libraw_r is the thread-safe build; plain libraw (or raw, on Windows) will also do.
find_library(LibRaw_LIBRARY NAMES raw_r libraw_r raw libraw
             HINTS /opt/homebrew/opt/libraw/lib /usr/local/opt/libraw/lib)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(LibRaw REQUIRED_VARS LibRaw_LIBRARY LibRaw_INCLUDE_DIR)

if(LibRaw_FOUND AND NOT TARGET LibRaw::LibRaw)
    add_library(LibRaw::LibRaw UNKNOWN IMPORTED)
    set_target_properties(LibRaw::LibRaw PROPERTIES
        IMPORTED_LOCATION "${LibRaw_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${LibRaw_INCLUDE_DIR}")
endif()
