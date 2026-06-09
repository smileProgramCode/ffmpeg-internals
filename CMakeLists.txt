cmake_minimum_required(VERSION 3.16)

project(ffmpeg_internals
        VERSION 0.1.0
        DESCRIPTION "Build the latest FFmpeg source with CMake and link against it"
        LANGUAGES CXX)

# ---------------------------------------------------------------------------
# Language settings
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 导出 compile_commands.json:clangd / CLion 代码分析据此精确解析头文件路径,
# 缓解远程工具链下 libav* 头文件「找不到、满屏爆红」的问题。
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
# 空 = 拉取 FFmpeg master(最新代码);也可填发行版 tag,例如 n7.1
set(FFMPEG_GIT_TAG "n7.1" CACHE STRING "FFmpeg git tag/branch (empty = latest master)")

# ---------------------------------------------------------------------------
# 拉取并构建 FFmpeg(ExternalProject_Add)
# 此文件提供:ffmpeg_external 目标、FFMPEG_INSTALL_DIR
# ---------------------------------------------------------------------------
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/BuildFFmpeg.cmake)

# ---------------------------------------------------------------------------
# C++20 示例程序:链接刚构建好的 FFmpeg 库
# ---------------------------------------------------------------------------
add_executable(ff-internals src/main.cpp)

# 保证 FFmpeg 先克隆、configure、make、make install 完毕,再编译 demo
add_dependencies(ff-internals ffmpeg_external)

target_include_directories(ff-internals PRIVATE ${FFMPEG_INSTALL_DIR}/include)
target_link_directories(ff-internals    PRIVATE ${FFMPEG_INSTALL_DIR}/lib)


# 你 configure 里启用了 filter=scale,所以同时链接 avfilter 方便后续扩展
target_link_libraries(ff-internals PRIVATE
                      avfilter
                      avformat
                      avcodec
                      swscale
                      swresample
                      avutil)

# 用动态库构建,运行时让 demo 能直接找到 FFmpeg 的 .so,不用手动设 LD_LIBRARY_PATH
set_target_properties(ff-internals PROPERTIES
    BUILD_RPATH "${FFMPEG_INSTALL_DIR}/lib"
    INSTALL_PATH "${FFMPEG_INSTALL_DIR}/lib")

message(STATUS "------------------------------------------------------------")
message(STATUS " C++ standard       : ${CMAKE_CXX_STANDARD}")
message(STATUS " FFmpeg ref         : ${FFMPEG_GIT_TAG} (empty = master)")
message(STATUS " FFmpeg install dir : ${FFMPEG_INSTALL_DIR}")
message(STATUS "------------------------------------------------------------")
