# The program, in four layers, each a library that uses only the ones to its left:
#
#   engine  <-  model  <-  render  <-  ui
#   (QtCore)    (QtCore)   (QtGui)     (Widgets)
#
# engine: pixel buffers, colour maths, raw decoding, filters.
# model:  the document and its recipe of steps over the raw file.
# render: running the recipe into images for the screen and for export.
# ui:     windows, panels, tools.
#
# Each library links only the Qt module of its layer, so the engine cannot draw, and
# tests/CheckLayers.cmake fails the tests if a file includes from a layer to its right.
# Mac-only code goes in platform/, and nowhere else.

# Warnings: treat the compiler as a reviewer.
function(px_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra)
    endif()
endfunction()

# Every layer includes as "engine/Image.h", "model/Recipe.h" and so on, from src/.
qt_add_library(pxengine STATIC
    engine/Image.cpp         engine/Image.h
    engine/ColorMath.cpp     engine/ColorMath.h
    engine/ColorManagement.cpp engine/ColorManagement.h
    engine/ColorChecker.cpp  engine/ColorChecker.h
    engine/CameraProfile.cpp engine/CameraProfile.h
    engine/RawDecoder.cpp    engine/RawDecoder.h
    engine/TiffFile.cpp      engine/TiffFile.h
)
target_include_directories(pxengine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
# Little CMS is PUBLIC: the render layer calls it too, for the display.
target_link_libraries(pxengine PUBLIC Qt6::Core LCMS2::LCMS2 PRIVATE LibRaw::LibRaw)
px_warnings(pxengine)

qt_add_library(pxmodel STATIC
    model/Recipe.cpp         model/Recipe.h
    model/ProfileFile.cpp    model/ProfileFile.h
)
target_link_libraries(pxmodel PUBLIC pxengine Qt6::Core)
px_warnings(pxmodel)

qt_add_library(pxrender STATIC
    render/DisplayImage.cpp  render/DisplayImage.h
    render/ImageFile.cpp     render/ImageFile.h
)
target_link_libraries(pxrender PUBLIC pxmodel Qt6::Gui)
px_warnings(pxrender)

qt_add_library(pxui STATIC
    ui/MainWindow.cpp        ui/MainWindow.h
    ui/ImageView.cpp         ui/ImageView.h
    ui/CalibrationDialog.cpp ui/CalibrationDialog.h
    platform/DisplayProfile.h
)
# The platform files: one per system, behind platform/DisplayProfile.h.
if(APPLE)
    target_sources(pxui PRIVATE platform/DisplayProfile_mac.mm)
    target_link_libraries(pxui PRIVATE "-framework AppKit")
else()
    target_sources(pxui PRIVATE platform/DisplayProfile.cpp)
endif()
target_link_libraries(pxui PUBLIC pxrender Qt6::Widgets)
px_warnings(pxui)

# The program itself: main() and nothing else, so everything above can be tested.
qt_add_executable(PX WIN32 MACOSX_BUNDLE main.cpp)
target_link_libraries(PX PRIVATE pxui)
target_compile_definitions(PX PRIVATE PX_VERSION="${PROJECT_VERSION}")
set_target_properties(PX PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER org.px.PX
    MACOSX_BUNDLE_BUNDLE_NAME PX
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
    # Qt's own Info.plist, plus the kinds of file PX opens from Finder.
    MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/Info.plist.in
)
px_warnings(PX)
