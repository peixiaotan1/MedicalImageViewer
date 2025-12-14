cmake_minimum_required(VERSION 3.16)

project(MedicalImageViewer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(QT_VERSION 6)
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Gui OpenGLWidgets)

find_package(DCMTK REQUIRED)
find_package(OpenCV REQUIRED)
include_directories(${OpenCV_INCLUDE_DIRS})

# Project sources
set(PROJECT_SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/DicomImageWidget.cpp
    src/DicomReader.cpp
    src/MainWindow.h
    src/DicomImageWidget.h
    src/DicomReader.h
    src/McWindow.h
    src/McWindow.cpp
    src/marching_cubes.h
    src/marching_cubes.cpp
    src/rcdialog.h
    src/rcdialog.cpp
)


add_executable(MedicalImageViewer ${PROJECT_SOURCES})

target_include_directories(MedicalImageViewer PRIVATE
    ${DCMTK_INCLUDE_DIRS}
    ${Qt6Widgets_INCLUDE_DIRS}
    ${CMAKE_SOURCE_DIR}/src
)

# Add DCMTK library directories
if(APPLE)
    target_link_directories(MedicalImageViewer PRIVATE
        /opt/homebrew/lib
        /usr/local/lib
    )
elseif(UNIX)
    target_link_directories(MedicalImageViewer PRIVATE
        /usr/lib
        /usr/local/lib
    )
endif()


# Link libraries
if(MSVC)
    target_link_libraries(MedicalImageViewer PRIVATE
        Qt6::Core
        Qt6::Widgets
        Qt6::Gui

        DCMTK::ofstd
        DCMTK::dcmdata  # This includes RLE decompression
        DCMTK::dcmimgle
        DCMTK::dcmimage
        DCMTK::dcmjpeg  # For JPEG decompression
        DCMTK::dcmjpls  # <-- ADD THIS LINE FOR JPEG-LS

        # Windows system libraries required by DCMTK
        iphlpapi
        ws2_32
        netapi32

        # Use the variable ${OpenCV_LIBS} which vcpkg populates
        # with the full paths to the debug and optimized libraries.
        ${OpenCV_LIBS}
        
        Qt6::OpenGLWidgets
        opengl32
    )
else()
    target_link_libraries(MedicalImageViewer PRIVATE
        Qt6::Core
        Qt6::Widgets
        Qt6::Gui
        ${DCMTK_LIBRARIES}
        ${OpenCV_LIBS}
        Qt6::OpenGLWidgets
        OpenGL::GL
    )
endif()

# Finalize Qt executable (Qt6 only)
if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(MedicalImageViewer)
endif()

# Windows-specific deployment settings
if(WIN32)
    # Copy Qt DLLs for Windows deployment
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        include(GNUInstallDirs)
        install(TARGETS MedicalImageViewer
            RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        )
    endif()
endif()


