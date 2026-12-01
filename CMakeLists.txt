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

    icon/app.rc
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

add_compile_definitions(__STDC_CONSTANT_MACROS)



# Дистрибутив собираем только в Release
if(WIN32 AND CMAKE_BUILD_TYPE STREQUAL "Release")
    set(DIST_DIR "${CMAKE_BINARY_DIR}/MediaPlayer")

    set_target_properties(MediaPlayer PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${DIST_DIR}"
    )

    # 1. Копируем FFmpeg DLL рядом с exe
    file(GLOB FFMPEG_DLLS "${FFMPEG_BIN_DIR}/*.dll")

    add_custom_command(TARGET MediaPlayer POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${FFMPEG_DLLS} "$<TARGET_FILE_DIR:MediaPlayer>"
        COMMENT "Копирование FFmpeg DLL"
    )

    # 2. Qt-библиотеки и плагины: через windeployqt
    find_program(WINDEPLOYQT_EXE windeployqt
        HINTS "C:/Qt/Qt5.14.2/mingw73_64/bin"
    )
    if(WINDEPLOYQT_EXE)
        add_custom_command(TARGET MediaPlayer POST_BUILD
            COMMAND "${WINDEPLOYQT_EXE}" --no-translations
                --no-angle --no-opengl-sw
                --compiler-runtime
                "$<TARGET_FILE:MediaPlayer>"
            COMMENT "windeployqt: копирование Qt DLL"
        )
    else()
        message(WARNING "windeployqt не найден — Qt DLL нужно скопировать вручную")
    endif()
endif()
