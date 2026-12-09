cmake_minimum_required(VERSION 3.16)

# Sets project name
project(projects_realtime LANGUAGES CXX C)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Sets C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Specifies required Qt components
find_package(Qt6 REQUIRED COMPONENTS Core)
find_package(Qt6 REQUIRED COMPONENTS Gui)
find_package(Qt6 REQUIRED COMPONENTS OpenGL)
find_package(Qt6 REQUIRED COMPONENTS OpenGLWidgets)
find_package(Qt6 REQUIRED COMPONENTS Xml)

# Allows you to include files from within those directories, without prefixing their filepaths
include_directories(src)

# Specifies .cpp and .h files to be passed to the compiler
add_executable(${PROJECT_NAME}
    src/main.cpp

    src/realtime.cpp
    src/mainwindow.cpp
    src/settings.cpp
    src/utils/scenefilereader.cpp
    src/utils/sceneparser.cpp

    src/mainwindow.h
    src/realtime.h
    src/settings.h
    src/utils/scenedata.h
    src/utils/scenefilereader.h
    src/utils/sceneparser.h
    src/utils/shaderloader.h
    src/utils/aspectratiowidget/aspectratiowidget.hpp

    src/utils/transforms.h
    src/camera/camera.h
    src/camera/camera.cpp
    src/camera/camerapath.h
    src/camera/camerapath.cpp

    src/shapes/shape.h
    src/shapes/shape.cpp
    src/shapes/primitives.h
    src/shapes/primitives.cpp
    src/shapes/geodesicsphere.h
    src/shapes/geodesicsphere.cpp
    src/shapes/lagoon.h
    src/shapes/lagoon.cpp
    src/gl/shapebuffer.h
    src/gl/shapebuffer.cpp

    src/gl/normalmap.h
    src/gl/normalmap.cpp
    src/lsystem/lsystem.h
    src/lsystem/lsystem.cpp
    src/lsystem/turtle.h
    src/lsystem/turtle.cpp
    src/lsystem/trees.h
    src/lsystem/trees.cpp
    src/lsystem/species.h
    src/lsystem/species.cpp

    src/postprocessing/colorgrading.h src/postprocessing/colorgrading.cpp
    src/postprocessing/bloom.h src/postprocessing/bloom.cpp

    # ---------- Particle Systems (Bryce) ----------
    src/particles/particlesystem.h
    src/particles/particlesystem.cpp

)

# GLM: this creates its library and allows you to `#include "glm/..."`
add_subdirectory(glm)

# GLEW: this creates its library and allows you to `#include "GL/glew.h"`
add_library(StaticGLEW STATIC glew/src/glew.c)
include_directories(${PROJECT_NAME} PRIVATE glew/include)

# Specifies libraries to be linked (Qt components, glew, etc)
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt::Core
    Qt::Gui
    Qt::OpenGL
    Qt::OpenGLWidgets
    Qt::Xml
    StaticGLEW
)

# Specifies other files
qt6_add_resources(${PROJECT_NAME} "Resources"
    PREFIX
        "/"
    FILES
        resources/shaders/default.frag
        resources/shaders/default.vert
        resources/shaders/postprocess.vert
        resources/shaders/postprocess.frag
        resources/shaders/shadow.vert
        resources/shaders/shadow.frag
        resources/shaders/colorgrading.frag
        resources/shaders/tonemapping.frag
        resources/shaders/bloomextract.frag
        resources/shaders/bloomblur.frag
        resources/shaders/bloomdownsample.frag
        resources/shaders/bloomcombine.frag
        resources/shaders/sky.frag
        # ---------- Particle Systems (Bryce) ----------
        resources/shaders/particle.vert
        resources/shaders/particle.frag
)

# GLEW: this provides support for Windows (including 64-bit)
if (WIN32)
  add_compile_definitions(GLEW_STATIC)
  target_link_libraries(${PROJECT_NAME} PRIVATE
    opengl32
    glu32
  )
endif()

# Set this flag to silence warnings on Windows
if (MSVC OR MSYS OR MINGW)
  set(CMAKE_CXX_FLAGS "-Wno-volatile")
endif()
# Set this flag to silence warnings on MacOS
if (APPLE)
  set(CMAKE_CXX_FLAGS "-Wno-deprecated-volatile")
endif()
