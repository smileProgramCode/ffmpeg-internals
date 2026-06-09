# ===========================================================================
# BuildFFmpeg.cmake
# 从 FFmpeg 官方仓库拉取源码,调用 configure + make 编译并安装到 build 树中。
#
# 给上层提供:
#   - ffmpeg_external   : ExternalProject_Add 目标,供 add_dependencies 使用
#   - FFMPEG_INSTALL_DIR: 头文件 / 库的安装前缀
# ===========================================================================

include(ExternalProject)
include(ProcessorCount)

ProcessorCount(NPROC)
if(NPROC EQUAL 0)
    set(NPROC 1)
endif()

set(FFMPEG_PREFIX      "${CMAKE_BINARY_DIR}/ffmpeg")
set(FFMPEG_INSTALL_DIR "${FFMPEG_PREFIX}/install")

# 预先创建 include 目录,避免 target_include_directories 在配置阶段抱怨路径不存在
file(MAKE_DIRECTORY "${FFMPEG_INSTALL_DIR}/include")

# --- git ref --------------------------------------------------------------
if(FFMPEG_GIT_TAG STREQUAL "")
    set(_FFMPEG_REF "master")
else()
    set(_FFMPEG_REF "${FFMPEG_GIT_TAG}")
endif()

# ---------------------------------------------------------------------------
# FFmpeg configure 参数
# 完整对应你提供的清单,并补齐 libfdk-aac 必需的 --enable-libfdk-aac /
# --enable-nonfree(否则带 --disable-everything 时
# --enable-decoder=libfdk_aac 会报 "unknown decoder libfdk_aac")。
# 注意:
#   - 安装路径由 ExternalProject 统一管理(${FFMPEG_INSTALL_DIR}),不再使用
#     你原来的 ./ffmpeg_build,这样 CMake 上层才能正确找到头文件和库。
#   - 必须先在系统里装好 libsrt 和 libfdk-aac 的开发包,configure 才能通过。
# ---------------------------------------------------------------------------
set(FFMPEG_CONFIGURE_FLAGS
    --prefix=${FFMPEG_INSTALL_DIR}
    --disable-everything
    --disable-static
    --enable-shared
    --enable-pic
    --enable-nonfree                        # libfdk-aac 需要(非自由许可)
    --enable-network
    --enable-libsrt                         # 启用 SRT 库封装
    --enable-libfdk-aac                     # 启用 fdk-aac 库封装
    --enable-protocol=tcp,udp,rtp,file,libsrt,rtmp,rtsp
    --enable-demuxer=rtsp,flv,mpegts,rtp,mov,mp4
    --enable-muxer=rtsp,flv,mpegts,mp4,mov
    --enable-decoder=h264,hevc,mp3,libfdk_aac,aac,pcm_alaw,pcm_mulaw
    --enable-encoder=pcm_alaw,pcm_mulaw
    --enable-filter=scale
    --enable-parser=h264
    --enable-parser=hevc
    --enable-parser=aac
    --enable-bsf=h264_mp4toannexb
    --enable-bsf=hevc_mp4toannexb
    --enable-bsf=aac_adtstoasc
    --enable-bsf=extract_extradata)

# ---------------------------------------------------------------------------
# ExternalProject:克隆 + configure + make + make install
# BUILD_IN_SOURCE:FFmpeg 的 configure 在源码目录里跑最稳
# ---------------------------------------------------------------------------
ExternalProject_Add(ffmpeg_external
    GIT_REPOSITORY    https://github.com/FFmpeg/FFmpeg.git
    GIT_TAG           ${_FFMPEG_REF}
    GIT_SHALLOW       TRUE
    GIT_PROGRESS      TRUE
    PREFIX            ${FFMPEG_PREFIX}
    BUILD_IN_SOURCE   TRUE
    CONFIGURE_COMMAND <SOURCE_DIR>/configure ${FFMPEG_CONFIGURE_FLAGS}
    BUILD_COMMAND     make -j${NPROC}
    INSTALL_COMMAND   make install
    BUILD_ALWAYS      FALSE
    LOG_CONFIGURE     TRUE
    LOG_BUILD         TRUE
    LOG_INSTALL       TRUE)