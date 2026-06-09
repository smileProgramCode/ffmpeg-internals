#include <iostream>
#include <string>
#include <iomanip>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/avutil.h>
#include <libavutil/error.h>
}

static std::string av_err2str_cpp (int errnum) {
  char buf[AV_ERROR_MAX_STRING_SIZE] = {0};
  av_strerror(errnum, buf, AV_ERROR_MAX_STRING_SIZE);
  return std::string(buf);
}

static const char* media_type_to_string(AVMediaType type) {
  switch (type) {
    case AVMEDIA_TYPE_VIDEO:    return "video";
    case AVMEDIA_TYPE_AUDIO:    return "audio";
    case AVMEDIA_TYPE_SUBTITLE: return "subtitle";
    default: return "unknown";
  }
}