cmake_minimum_required(VERSION 3.16)

project(ffmpeg_internals
        VERSION 0.1.0
        DESCRIPTION "Build FFmpeg with CMake; one program per lesson source file"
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

# 所有课程程序统一输出到 build/bin,方便查找
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# ---------------------------------------------------------------------------
# add_lesson():一个课程入口 .cpp -> 一个可执行程序
# ---------------------------------------------------------------------------
# 把每个带 main() 的源文件统一处理:建 target、依赖 FFmpeg 构建、配好头文件/
# 库路径与链接。新增课程时无需改本文件,只要往 lessons/ 丢 .cpp 即可。
function(add_lesson src)
    # 文件名(不含扩展名)即程序名,如 lessons/01_hello.cpp -> 01_hello
    get_filename_component(name "${src}" NAME_WE)

    add_executable(${name} "${src}")

    # 保证 FFmpeg 先 clone/configure/make/install 完毕,再编译本课程
    add_dependencies(${name} ffmpeg_external)

    target_include_directories(${name} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include      # 课程公用头文件(header-only)
        ${FFMPEG_INSTALL_DIR}/include)           # FFmpeg 头文件

    target_link_directories(${name} PRIVATE ${FFMPEG_INSTALL_DIR}/lib)

    target_link_libraries(${name} PRIVATE
        avfilter avformat avcodec swscale swresample avutil)

    # 用动态库构建,运行时让程序直接找到 FFmpeg 的 .so,不必手动设 LD_LIBRARY_PATH
    set_target_properties(${name} PROPERTIES
        BUILD_RPATH "${FFMPEG_INSTALL_DIR}/lib")
endfunction()

# ---------------------------------------------------------------------------
# 自动扫描 lessons/ 下所有 .cpp,各生成一个程序
# CONFIGURE_DEPENDS:新增/删除文件后,构建时自动重新检测,无需手动 reload CMake
# ---------------------------------------------------------------------------
file(GLOB LESSON_SOURCES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/lessons/*.cpp")

if(NOT LESSON_SOURCES)
    message(WARNING "lessons/ 下没有找到任何 .cpp;放一个带 main() 的源文件进去再构建。")
endif()

foreach(src IN LISTS LESSON_SOURCES)
    add_lesson("${src}")
endforeach()

list(LENGTH LESSON_SOURCES _lesson_count)
message(STATUS "------------------------------------------------------------")
message(STATUS " C++ standard       : ${CMAKE_CXX_STANDARD}")
message(STATUS " FFmpeg ref         : ${FFMPEG_GIT_TAG} (empty = master)")
message(STATUS " FFmpeg install dir : ${FFMPEG_INSTALL_DIR}")
message(STATUS " Lessons found      : ${_lesson_count}")
message(STATUS "------------------------------------------------------------")
