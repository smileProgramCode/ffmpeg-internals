#include <iostream>
#include <string>
#include <vector>
#include <iomanip>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/packet.h>
#include <libavutil/avutil.h>
#include <libavutil/error.h>
}

static std::string av_err2str_cpp(int errnum) {
  char buf[AV_ERROR_MAX_STRING_SIZE] = {0};
  av_strerror(errnum, buf, sizeof(buf));
  return std::string(buf);
}

static const char* media_type_to_string(AVMediaType type) {
  switch (type) {
  case AVMEDIA_TYPE_VIDEO:    return "video";
  case AVMEDIA_TYPE_AUDIO:    return "audio";
  case AVMEDIA_TYPE_SUBTITLE: return "subtitle";
  case AVMEDIA_TYPE_DATA:     return "data";
  default:                    return "unknown";
  }
}

static std::string ts_to_seconds_str(int64_t ts, AVRational time_base) {
  if (ts == AV_NOPTS_VALUE) {
    return "N/A";
  }

  double seconds = ts * av_q2d(time_base);
  std::ostringstream oss;
  oss << std::fixed << std::setprecision(6) << seconds;
  return oss.str();
}

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cerr << "Usage: " << argv[0] << " <input media file>\n";
    return -1;
  }

  const char* input_file = argv[1];
  AVFormatContext* fmt_ctx = nullptr;

  int ret = avformat_open_input(&fmt_ctx, input_file, nullptr, nullptr);
  if (ret < 0) {
    std::cerr << "[ERROR] avformat_open_input failed: "
                  << av_err2str_cpp(ret) << std::endl;
    return -1;
  }

  ret = avformat_find_stream_info(fmt_ctx, nullptr);
  if (ret < 0) {
    std::cerr << "[ERROR] avformat_find_stream_info failed: "
                  << av_err2str_cpp(ret) << std::endl;
    avformat_close_input(&fmt_ctx);
    return -1;
  }

  AVPacket* pkt = av_packet_alloc();
  if (!pkt) {
    std::cerr << "[ERROR] av_packet_alloc failed." << std::endl;
    avformat_close_input(&fmt_ctx);
    return -1;
  }

  std::vector<int64_t> packet_count(fmt_ctx->nb_streams, 0);

  std::cout << "=============== Read Packets ===============" << std::endl;

  while ((ret = av_read_frame(fmt_ctx, pkt)) >= 0) {
    AVStream *st = fmt_ctx->streams[pkt->stream_index];
    AVCodecParameters* codecpar = st->codecpar;

    packet_count[pkt->stream_index]++;


    std::cout << "stream_index=" << pkt->stream_index
              << " type=" << media_type_to_string(codecpar->codec_type)
              << " size=" << pkt->size
              << " pts=" << pkt->pts
              << " pts_time=" << ts_to_seconds_str(pkt->pts, st->time_base)
              << " dts=" << pkt->dts
              << " dts_time=" << ts_to_seconds_str(pkt->dts, st->time_base)
              << " duration_time" << ts_to_seconds_str(pkt->duration, st->time_base)
              << " key=" << ((pkt->flags & AV_PKT_FLAG_KEY) ? "1" : "0")
              << std::endl;

    av_packet_unref(pkt);
  }

  if (ret != AVERROR_EOF) {
    std::cerr << "[ERROR] av_read_frame failed: "
                  << av_err2str_cpp(ret) << std::endl;
  }

  std::cout << "\n=============== Packet Summary ===============" << std::endl;

  for (unsigned int i = 0; i < fmt_ctx->nb_streams; ++i) {
    AVStream* st = fmt_ctx->streams[i];
    AVCodecParameters* codecpar = st->codecpar;

    std::cout << " stream #" << i
              << " type=" << media_type_to_string(codecpar->codec_type)
              << " packets=" << packet_count[i]
              << std::endl;
  }

  av_packet_free(&pkt);
  avformat_close_input(&fmt_ctx);
  return 0;
}