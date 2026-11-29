cmake_minimum_required(VERSION 3.20)
project(audio_video_learning_lab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_subdirectory(labs/01-av-foundation)

option(BUILD_FFMPEG_LAB "Build FFmpeg-dependent exercises" OFF)
if(BUILD_FFMPEG_LAB)
    add_subdirectory(labs/02-ffmpeg)
endif()
