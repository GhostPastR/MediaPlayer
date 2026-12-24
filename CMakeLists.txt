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
    src/system/system_function.h
    src/system/system_function.cpp

    src/struct/mediastruct.h
    src/struct/mediaclock.h
    src/struct/mediaclock.cpp
    src/struct/safequeue.h
    src/struct/barrier.h
    src/struct/barrier.cpp

    src/decoders/decoderworker.cpp
    src/decoders/decoderworker.h
    src/decoders/videodecoder.cpp
    src/decoders/videodecoder.h
    src/decoders/pausedecoder.cpp
    src/decoders/pausedecoder.h
    src/decoders/audiodecoder.h
    src/decoders/audiodecoder.cpp
    src/decoders/managerdecoder.cpp
    src/decoders/managerdecoder.h
    src/decoders/device/audiodevice.cpp
    src/decoders/device/audiodevice.h
    src/decoders/device/iprocessor.h
    src/decoders/device/rubberbandprocessor.cpp
    src/decoders/device/rubberbandprocessor.h
    src/decoders/device/sonicprocessor.cpp
    src/decoders/device/sonicprocessor.h
    src/decoders/device/processordelegate.cpp
    src/decoders/device/processordelegate.h

    src/gui/config_gui.h
    src/gui/model_playlist/struct_model.h
    src/gui/model_playlist/playlistmodel.cpp
    src/gui/model_playlist/playlistmodel.h
    src/gui/model_playlist/removebuttondelegate.cpp
    src/gui/model_playlist/removebuttondelegate.h
    src/gui/model_playlist/fullrowdropstyle.cpp
    src/gui/model_playlist/fullrowdropstyle.h
    src/gui/model_playlist/playingrowdelegate.cpp
    src/gui/model_playlist/playingrowdelegate.h

    src/gui/glclass/gl_struct.h
    src/gui/glclass/glart.cpp
    src/gui/glclass/glart.h
    src/gui/glclass/glshot.cpp
    src/gui/glclass/glshot.h

    src/gui/audioslider.cpp
    src/gui/audioslider.h
    src/gui/seekslider.cpp
    src/gui/seekslider.h
    src/gui/videoglwidget.cpp
    src/gui/videoglwidget.h
    src/gui/helpwidget.cpp
    src/gui/helpwidget.h
    src/gui/animationpanel.cpp
    src/gui/animationpanel.h
    src/gui/resourceloader.cpp
    src/gui/resourceloader.h

    src/controller/patternspeed.cpp
    src/controller/patternspeed.h
    src/controller/patterntime.cpp
    src/controller/patterntime.h
    src/controller/voicecontroller.cpp
    src/controller/voicecontroller.h
    src/controller/commandparser.cpp
    src/controller/commandparser.h

    src/formplaylist.cpp
    src/formplaylist.h
    src/formplaylist.ui
    src/widget.cpp
    src/widget.h
    src/widget.ui

    src/main.cpp

    submodule/miniaudio/miniaudio.c
    submodule/rubberband-default/single/RubberBandSingle.cpp

    resources/app.rc
    resources/resources.qrc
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

add_library(sonic_lib STATIC submodule/sonic/sonic.c)
target_include_directories(MediaPlayer PRIVATE submodule/sonic)
target_link_libraries(MediaPlayer PRIVATE sonic_lib)

target_include_directories(MediaPlayer PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/libs/vosk/include")
target_link_directories(MediaPlayer PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/libs/vosk/lib")
target_link_libraries(MediaPlayer PRIVATE libvosk)

set_target_properties(MediaPlayer PROPERTIES
    WIN32_EXECUTABLE $<IF:$<CONFIG:Debug>,FALSE,TRUE>
)



add_compile_definitions(__STDC_CONSTANT_MACROS)

add_custom_command(TARGET MediaPlayer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/resources/commands.json"
        "$<TARGET_FILE_DIR:MediaPlayer>/resources/commands.json"
    COMMENT "Copying commands.json to output directory"
)

add_custom_command(TARGET MediaPlayer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/resources/hotkeys.json"
        "$<TARGET_FILE_DIR:MediaPlayer>/resources/hotkeys.json"
)

add_custom_command(TARGET MediaPlayer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/resources/numbers.json"
        "$<TARGET_FILE_DIR:MediaPlayer>/resources/numbers.json"
)

set(VOSK_MODEL_ARCHIVE "${CMAKE_SOURCE_DIR}/ready_made_library/vosk-model-small-ru.zip")
set(VOSK_MODEL_DIR "${CMAKE_BINARY_DIR}/resources/models/vosk-model-small-ru")

if(NOT EXISTS "${VOSK_MODEL_DIR}")
    message(STATUS "Extracting Vosk model...")
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/resources/models")

    if(CMAKE_VERSION VERSION_GREATER_EQUAL "3.18")
        file(ARCHIVE_EXTRACT
            INPUT "${VOSK_MODEL_ARCHIVE}"
            DESTINATION "${CMAKE_BINARY_DIR}/resources/models"
        )
    else()
        execute_process(
            COMMAND ${CMAKE_COMMAND} -E tar xf "${VOSK_MODEL_ARCHIVE}"
            WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/resources/models"
            RESULT_VARIABLE EXTRACT_RESULT
        )
        if(NOT EXTRACT_RESULT EQUAL 0)
            message(FATAL_ERROR "Failed to extract Vosk model")
        endif()
    endif()
endif()

add_custom_command(TARGET MediaPlayer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${VOSK_MODEL_DIR}"
        "$<TARGET_FILE_DIR:MediaPlayer>/resources/models/vosk-model-small-ru"
    COMMENT "Copying Vosk model to output directory"
)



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

    # 3. Копируем vosk рядом с exe
    add_custom_command(TARGET MediaPlayer POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/libs/vosk/lib"
            "$<TARGET_FILE_DIR:MediaPlayer>"
        COMMENT "Copying Vosk libraries to output directory"
    )
endif()
