# Finds Little CMS 2, which handles ICC colour profiles, and makes the target
# LCMS2::LCMS2. Like LibRaw, it ships no CMake file of its own.
#
#   Mac:     brew install little-cms2
#   Linux:   sudo apt install liblcms2-dev
#   Windows: vcpkg install lcms

find_path(LCMS2_INCLUDE_DIR lcms2.h
          HINTS /opt/homebrew/opt/little-cms2/include /usr/local/opt/little-cms2/include)
find_library(LCMS2_LIBRARY NAMES lcms2 liblcms2
             HINTS /opt/homebrew/opt/little-cms2/lib /usr/local/opt/little-cms2/lib)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(LCMS2 REQUIRED_VARS LCMS2_LIBRARY LCMS2_INCLUDE_DIR)

if(LCMS2_FOUND AND NOT TARGET LCMS2::LCMS2)
    add_library(LCMS2::LCMS2 UNKNOWN IMPORTED)
    set_target_properties(LCMS2::LCMS2 PROPERTIES
        IMPORTED_LOCATION "${LCMS2_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${LCMS2_INCLUDE_DIR}")
endif()
