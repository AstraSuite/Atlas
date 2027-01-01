cmake_minimum_required(VERSION 3.21)

project(atlas LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

include(GNUInstallDirs)
include(cmake/version.cmake)

find_package(Qt6 6.10 REQUIRED COMPONENTS Core Gui Widgets Qml Quick QuickControls2 Concurrent Network Multimedia ShaderTools)
find_package(KF6KIO 6.0 REQUIRED)
find_package(KF6Solid 6.0 REQUIRED)
find_package(KF6Bookmarks 6.0 REQUIRED)
find_package(KF6FileMetaData 6.0 REQUIRED)
find_package(KF6CoreAddons 6.0 REQUIRED)
find_package(KF6Service 6.0 REQUIRED)
qt_standard_project_setup(REQUIRES 6.10)
# Keep the QML module folder (build/qml/atlas) apart from the atlas binary.
set(QT_QML_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml")

add_subdirectory(third_party/m3shapes)

qt_add_executable(atlas)

file(GLOB_RECURSE ATLAS_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.hpp")
file(GLOB_RECURSE ATLAS_QML RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/qml/*.qml"
    "${CMAKE_CURRENT_SOURCE_DIR}/qml/*.js")
list(SORT ATLAS_QML)

set(ATLAS_RESOURCES
    assets/fonts/GoogleSansFlex.ttf
    assets/fonts/MaterialSymbolsRounded.ttf
    assets/material_icons.txt
    assets/nerd_symbols.codepoints
    assets/atlas.png
    assets/atlas.svg
    assets/runner/assets/default_200_percent/200-offline-sprite.png
    assets/runner/assets/default_200_percent/200-offline-sprite-inverted.png
    assets/runner/sounds/press.wav
    assets/runner/sounds/hit.wav
    assets/runner/sounds/reached.wav)

# Everything lives under qrc:/qt/qml/atlas/, where the QML expects it.
# NO_GENERATE_EXTRA_QMLDIRS: Qt 6.8+ (policy QTP0004) writes a qmldir into
# every QML subfolder that points back at this module. main.qml's folder then
# brings in "atlas" a second time beside its own "import atlas", and on Qt
# 6.12.1 an installed Atlas fails to start with '"atlas" is ambiguous'.
qt_add_qml_module(atlas
    URI atlas
    VERSION 1.0
    NO_PLUGIN
    NO_GENERATE_EXTRA_QMLDIRS
    QML_FILES ${ATLAS_QML}
    RESOURCES ${ATLAS_RESOURCES}
    SOURCES ${ATLAS_SOURCES})

# Shaders for the vendored caelestia blobs, at the :/shaders/ paths they load.
qt_add_shaders(atlas "atlas_blob_shaders"
    BATCHABLE OPTIMIZED NOHLSL NOMSL
    GLSL "300es,330"
    PREFIX "/"
    BASE src/vendor/caelestia/blobs
    FILES
        src/vendor/caelestia/blobs/shaders/blob.frag
        src/vendor/caelestia/blobs/shaders/blob.vert)

# qmltyperegistrar includes headers by file name, so every source folder is
# an include path; header names must stay unique across folders.
set(ATLAS_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/src")
foreach(_file IN LISTS ATLAS_SOURCES)
    get_filename_component(_dir "${_file}" DIRECTORY)
    list(APPEND ATLAS_INCLUDE_DIRS "${_dir}")
endforeach()
list(REMOVE_DUPLICATES ATLAS_INCLUDE_DIRS)
target_include_directories(atlas PRIVATE ${ATLAS_INCLUDE_DIRS})
target_compile_definitions(atlas PRIVATE ATLAS_VERSION="${ATLAS_VERSION}")
target_link_libraries(atlas PRIVATE
    Qt::Core Qt::Gui Qt::Widgets Qt::Qml Qt::Quick Qt::QuickControls2
    Qt::Concurrent Qt::Network Qt::Multimedia
    atlas_m3shapes atlas_m3shapesplugin
    KF6::KIOCore KF6::KIOGui KF6::KIOWidgets KF6::KIOFileWidgets KF6::Bookmarks KF6::Solid KF6::FileMetaData KF6::CoreAddons KF6::Service)

install(TARGETS atlas RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES assets/atlas.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES assets/atlas.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(FILES assets/atlas.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/pixmaps)

# Tests: ctest --test-dir build
include(CTest)
if(BUILD_TESTING)
    add_executable(execline_test tests/execline_test.cpp src/util/execline.cpp)
    target_include_directories(execline_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_link_libraries(execline_test PRIVATE Qt::Core)
    add_test(NAME execline COMMAND execline_test)
endif()
