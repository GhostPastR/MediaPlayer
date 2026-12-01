cmake_minimum_required(VERSION 3.21)

project(MediaPlayer LANGUAGES C CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt5 COMPONENTS Widgets Multimedia REQUIRED)

add_executable(MediaPlayer
    src/main.cpp
    src/widget.cpp
    src/widget.h
    src/videowidget.cpp
    src/videowidget.h
    src/decoderworker.cpp
    src/decoderworker.h
    src/seekslider.cpp
    src/seekslider.h
    src/videodecoder.cpp
    src/videodecoder.h
    src/pausedecoder.cpp
    src/pausedecoder.h
    src/audiodecoder.h
    src/audiodecoder.cpp
    src/mediastruct.h
    src/audiodevice.cpp
    src/audiodevice.h
    src/mediaclock.h
    src/mediaclock.cpp
    src/rubberbandprocessor.cpp
    src/rubberbandprocessor.h
    src/barrier.h
    src/barrier.cpp
    src/safequeue.h
    src/widget.ui

    submodule/miniaudio/miniaudio.c
    submodule/rubberband-default/single/RubberBandSingle.cpp
)

target_compile_options(MediaPlayer PRIVATE
    $<$<CONFIG:Release>:-O2>
    $<$<CONFIG:Debug>:-O0;-g>
)

target_link_libraries(MediaPlayer PRIVATE Qt5::Widgets Qt5::Multimedia)
target_include_directories(MediaPlayer PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/submodule/miniaudio)

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(FFMPEG_ARCH_DIR "x64")
    set(FFMPEG_LIB_DIR  "${CMAKE_CURRENT_SOURCE_DIR}/libs/ffmpeg/x64/lib")
    set(FFMPEG_INC_DIR  "${CMAKE_CURRENT_SOURCE_DIR}/libs/ffmpeg/x64/include")
    set(FFMPEG_BIN_DIR  "${CMAKE_CURRENT_SOURCE_DIR}/libs/ffmpeg/x64/bin")
elseif(CMAKE_SIZEOF_VOID_P EQUAL 4)
    set(FFMPEG_ARCH_DIR "x86")
    set(FFMPEG_LIB_DIR  "${CMAKE_CURRENT_SOURCE_DIR}/libs/ffmpeg/x86/lib")
    set(FFMPEG_INC_DIR  "${CMAKE_CURRENT_SOURCE_DIR}/libs/ffmpeg/x86/include")
    set(FFMPEG_BIN_DIR  "${CMAKE_CURRENT_SOURCE_DIR}/libs/ffmpeg/x86/bin")
else()
    message(FATAL_ERROR "Неизвестная разрядность цели")
endif()

target_include_directories(MediaPlayer PRIVATE "${FFMPEG_INC_DIR}")
target_link_directories(MediaPlayer PRIVATE "${FFMPEG_LIB_DIR}")
target_link_libraries(MediaPlayer PRIVATE "${FFMPEG_BIN_DIR}")
target_link_libraries(MediaPlayer PRIVATE
    avformat
    avcodec
    avutil
    swscale
    swresample
    avfilter
)

set(RUBBERBAND_ROOT "submodule/rubberband-default")
target_include_directories(MediaPlayer PRIVATE "${RUBBERBAND_ROOT}/rubberband")

set_target_properties(MediaPlayer PROPERTIES
    WIN32_EXECUTABLE $<IF:$<CONFIG:Debug>,FALSE,TRUE>
)

#if(WIN32)
#    get_target_property(_qmake Qt5::qmake IMPORTED_LOCATION)
#    get_filename_component(_qt_bin "${_qmake}" DIRECTORY)
#    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${_qt_bin}")
#    message(STATUS "windeployqt: ${WINDEPLOYQT_EXECUTABLE}")

#    set(DEPLOY_DIR "${CMAKE_BINARY_DIR}/deploy")

#    if(WINDEPLOYQT_EXECUTABLE)
#        add_custom_command(TARGET MediaPlayer POST_BUILD
#            COMMAND ${CMAKE_COMMAND} -E make_directory "${DEPLOY_DIR}"
#            COMMAND "${WINDEPLOYQT_EXECUTABLE}" --dir "${DEPLOY_DIR}" "$<TARGET_FILE:MediaPlayer>"
#            COMMENT "windeployqt -> ${DEPLOY_DIR}"
#            VERBATIM
#        )
#    endif()

#    if(EXISTS "${FFMPEG_ROOT}/bin")
#        add_custom_command(TARGET MediaPlayer POST_BUILD
#            COMMAND ${CMAKE_COMMAND} -E copy_directory
#                "${FFMPEG_ROOT}/bin" "${DEPLOY_DIR}"
#            COMMENT "FFmpeg DLLs -> ${DEPLOY_DIR}"
#        )
#    endif()
#endif()

add_compile_definitions(__STDC_CONSTANT_MACROS)
