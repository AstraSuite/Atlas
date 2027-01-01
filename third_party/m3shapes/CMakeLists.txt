# M3Shapes by soramanew (https://github.com/soramanew/m3shapes, 8a6fe89),
# Apache-2.0: Material 3 shapes and morphs for Qt Quick. Vendored unchanged
# but for this build file, which makes it a static QML module under its own
# URI (AtlasShapes) so it never clashes with a system-installed M3Shapes.

qt_add_qml_module(atlas_m3shapes
    STATIC
    URI AtlasShapes
    VERSION 1.0
    SOURCES
        include/m3shapes/core/point.hpp
        include/m3shapes/core/utils.hpp
        include/m3shapes/core/cornerrounding.hpp
        include/m3shapes/core/cubic.hpp
        src/core/cubic.cpp
        include/m3shapes/core/feature.hpp
        src/core/feature.cpp
        include/m3shapes/core/roundedpolygon.hpp
        src/core/roundedpolygon.cpp
        include/m3shapes/morph/floatmapping.hpp
        src/morph/floatmapping.cpp
        include/m3shapes/morph/polygonmeasure.hpp
        src/morph/polygonmeasure.cpp
        include/m3shapes/morph/featuremapping.hpp
        src/morph/featuremapping.cpp
        include/m3shapes/morph/morph.hpp
        src/morph/morph.cpp
        include/m3shapes/shapes/shapes.hpp
        src/shapes/shapes.cpp
        include/m3shapes/shapes/materialshapes.hpp
        src/shapes/materialshapes.cpp
        include/m3shapes/qml/materialshapeitem.hpp
        src/qml/materialshapeitem.cpp
        include/m3shapes/qml/smoothshapematerial.hpp
        src/qml/smoothshapematerial.cpp)

# Embedded at :/m3shapes/shaders/*.qsb, where SmoothShapeShader loads them.
qt_add_shaders(atlas_m3shapes "atlas_m3shapes_shaders"
    PREFIX "/m3shapes"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/src"
    FILES
        src/shaders/smoothshape.vert
        src/shaders/smoothshape.frag)

target_include_directories(atlas_m3shapes
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include/m3shapes/qml")
target_link_libraries(atlas_m3shapes PUBLIC Qt::Core Qt::Quick Qt::Qml)
