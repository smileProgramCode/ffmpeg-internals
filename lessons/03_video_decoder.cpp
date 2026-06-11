#include <iostream>
#include <string>
#include <vector>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavcodec/packet.h>
#include <libavutil/avutil.h>
#include <libavutil/error.h>
#include <libavutil/pixdesc.h>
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

static int decode_and_print(AVCodecContext* dec_ctx, AVPacket* pkt, AVFrame* frame, int64_t& frame_count) {
  int ret = avcodec_send_packet(dec_ctx, pkt);
  if (ret < 0) {
    std::cerr << "[ERROR] avcodec_send_packet failed: "
                  << av_err2str_cpp(ret) << std::endl;
    return ret;
  }

  while (true) {
    ret = avcodec_receive_frame(dec_ctx, frame);
    if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
      return 0;
    }

    if (ret < 0) {
      std::cerr << "[ERROR] avcodec_receive_frame failed: "
                      << av_err2str_cpp(ret) << std::endl;
      return ret;
    }

    ++frame_count;

    const char* pix_name = av_get_pix_fmt_name(static_cast<AVPixelFormat>(frame->format));

    if (!pix_name) {
      pix_name = "unknown";
    }

    std::cout << "[Frame "    << frame_count << "] "
              << " pts="      << frame->pts
              << " width="    << frame->width
              << " height="   << frame->height
              << " format="    << pix_name
              << " key_frame=" << frame->key_frame
              << std::endl;
    av_frame_unref(frame);
  }
}

int main(int argc, char* argv[]) {
  if (argc < 2) {
    std::cerr << "Usage: " << argv[0] << " <input media file>\n";
    return -1;
  }

  const char* input_file = argv[1];
  AVFormatContext* fmt_ctx = nullptr;
  AVCodecContext* dec_ctx = nullptr;
  AVPacket* pkt = nullptr;
  AVFrame* frame = nullptr;


  int ret = 0;
  int video_stream_index = -1;
  int64_t frame_count = 0;

  ret = avformat_open_input(&fmt_ctx, input_file, nullptr, nullptr);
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

  for (unsigned int i = 0; i < fmt_ctx->nb_streams; i++) {
    AVStream* st = fmt_ctx->streams[i];
    AVCodecParameters* codecpar = st->codecpar;

    if (codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
      video_stream_index = i;
      break;
    }
  }

  if (video_stream_index < 0) {
    std::cerr << "[ERROR] no video stream found." << std::endl;
    avformat_close_input(&fmt_ctx);
    return -1;
  }

  AVStream *video_stream = fmt_ctx->streams[video_stream_index];
  AVCodecParameters* codecpar = video_stream->codecpar;

  const AVCodec* decoder = avcodec_find_decoder(codecpar->codec_id);
  if (decoder == nullptr) {
    std::cerr << "[ERROR] decoder not found for codec_id=" << codecpar->codec_id << std::endl;
    avformat_close_input(&fmt_ctx);
    return -1;
  }

  dec_ctx = avcodec_alloc_context3(decoder);

  if (!dec_ctx) {
    std::cerr << "[ERROR] avcodec_alloc_context3 failed." << std::endl;
    avformat_close_input(&fmt_ctx);
    return -1;
  }

  ret = avcodec_parameters_to_context(dec_ctx, codecpar);
  if (ret < 0) {
    std::cerr << "[ERROR] avcodec_parameters_to_context failed: "
                  << av_err2str_cpp(ret) << std::endl;
    avcodec_free_context(&dec_ctx);
    avformat_close_input(&fmt_ctx);
    return -1;
  }

  ret = avcodec_open2(dec_ctx, decoder, nullptr);
  if (ret < 0) {
    std::cerr << "[ERROR] avcodec_open2 failed: "
                  << av_err2str_cpp(ret) << std::endl;
    avcodec_free_context(&dec_ctx);
    avformat_close_input(&fmt_ctx);
    return -1;
  }

  pkt = av_packet_alloc();
  frame = av_frame_alloc();

  if (!pkt || !frame) {
    std::cerr << "[ERROR] failed to allocate packet/frame." << std::endl;
    av_packet_free(&pkt);
    av_frame_free(&frame);
    avcodec_free_context(&dec_ctx);
    avformat_close_input(&fmt_ctx);
    return -1;
  }

  std::cout << "========== Start Decoding ==========" << std::endl;
  std::cout << "video stream index: " << video_stream_index << std::endl;
  std::cout << "decoder: " << decoder->name << std::endl;
  std::cout << "====================================" << std::endl;

  while ((ret = av_read_frame(fmt_ctx, pkt)) >= 0) {
    if (pkt->stream_index == video_stream_index) {
      ret = decode_and_print(dec_ctx, pkt, frame, frame_count);
      if (ret < 0) {
        av_packet_unref(pkt);
        break;
      }
    }

    av_packet_unref(pkt);
  }

  if (ret == AVERROR_EOF || ret >= 0) {
    ret = decode_and_print(dec_ctx, nullptr, frame, frame_count);
    if (ret < 0) {
      std::cerr << "[ERROR] flush decoder failed." << std::endl;
    }
  }

  std::cout << "========== Decode Finished ==========" << std::endl;
  std::cout << "total decoded frames: " << frame_count << std::endl;

  av_packet_free(&pkt);
  av_frame_free(&frame);
  avcodec_free_context(&dec_ctx);
  avformat_close_input(&fmt_ctx);

}