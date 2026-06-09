#pragma once
// ============================================================================
//  ff_common.hpp —— 课程公用辅助代码(header-only)
//  ---------------------------------------------------------------------------
//  约定:不单独编库,公用代码全部以 inline 函数 / 模板放在本头文件里,
//  各课程源文件 #include "ff_common.hpp" 直接用。inline 保证多个 .cpp 同时
//  包含也不会重复定义(ODR)。
//
//  FFmpeg 是 C 库,在 C++ 里必须用 extern "C" 包住头文件,避免名字修饰导致
//  链接错误。
// ============================================================================
#include <string>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/avutil.h>
#include <libavutil/error.h>
}

// FFmpeg 自带的 av_err2str 是个宏(在 libavutil/error.h 中),在 C++ 里直接当
// 函数名用会被宏展开导致编译错误。这里提供一个返回 std::string 的安全版本。
inline std::string av_err2string(int errnum) {
    char buf[AV_ERROR_MAX_STRING_SIZE] = {0};
    av_strerror(errnum, buf, AV_ERROR_MAX_STRING_SIZE);
    return std::string(buf);
}
