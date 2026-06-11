#include <iostream>
#include <string>
#include <cstdio>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavcodec/packet.h>
#include <libavutil/avutil.h>
#include <libavutil/error.h>
#include <libavutil/frame.h>
#include <libavutil/imgutils.h>
#include <libavutil/pixdesc.h>
#include <libswscale/swscale.h>
}

static std::string av_err2str_cpp(int errnum) {
  char buf[AV_ERROR_MAX_STRING_SIZE] = {0};
  av_strerror(errnum, buf, sizeof(buf));
  return std::string(buf);
}

static bool save_ppm(const char* filename, uint8_t* data, int linesize, int width, int height) {
  FILE *fp = std::fopen(filename, "wb");
  if (!fp) {
    return false;
  }

  std::fprintf(fp, "P6\n%d %d\n255\n", width, height);

  for (int y = 0; y < height; y++) {
   std::fwrite(data + y * linesize, 1, width * 3, fp);
  }

  std::fclose(fp);
  return true;
}

int main(int argc, char* argv[]) {
  if (argc < 2) {
    std::cerr << "Usage: " << argv[0] << " <input media file>\n";
    return -1;
  }

  int decoded_frame_count = 0;
  const int save_target_frame = 30;

  const char* input_file = argv[1];

  AVFormatContext* fmt_ctx = nullptr;
  AVCodecContext* dec_ctx = nullptr;
  AVPacket* pkt = nullptr;
  AVFrame* frame = nullptr;

  SwsContext* sws_ctx = nullptr;

  int ret = 0;
  int video_stream_index = -1;
  bool saved = false;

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

  for (unsigned int i =0; i < fmt_ctx->nb_streams; ++i) {
    if (fmt_ctx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
      video_stream_index = i;
      break;
    }
  }

  if (video_stream_index < 0) {
    std::cerr << "[ERROR] no video stream found." << std::endl;
    avformat_close_input(&fmt_ctx);
    return -1;
  }

  AVStream* video_stream = fmt_ctx->streams[video_stream_index];
  AVCodecParameters* codecpar = video_stream->codecpar;

  const AVCodec* decoder = avcodec_find_decoder(codecpar->codec_id);
  if (!decoder) {
    std::cerr << "[ERROR] decoder not found." << std::endl;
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

  while ((ret = av_read_frame(fmt_ctx, pkt)) >= 0 && !saved) {
    if (pkt->stream_index != video_stream_index) {
      av_packet_unref(pkt);
      continue;
    }

    ret = avcodec_send_packet(dec_ctx, pkt);
    av_packet_unref(pkt);

    if (ret < 0) {
      std::cerr << "[ERROR] avcodec_send_packet failed: "
                      << av_err2str_cpp(ret) << std::endl;
      break;
    }

    while (ret >= 0 && !saved) {
      ret = avcodec_receive_frame(dec_ctx, frame);
      if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
        break;
      }
      if (ret < 0) {
        std::cerr << "[ERROR] avcodec_receive_frame failed: "
                          << av_err2str_cpp(ret) << std::endl;
        break;
      }

      const char* src_fmt_name = av_get_pix_fmt_name(static_cast<AVPixelFormat>(frame->format));
      if (!src_fmt_name) {
        src_fmt_name = "unknown";
      }

      decoded_frame_count++;
      std::cout << "[INFO] decoded first frame:"
                << " width=" << frame->width
                << " height=" << frame->height
                << " format=" << src_fmt_name
                << " linesize=" << frame->linesize[0]
                << std::endl;

      if (decoded_frame_count < save_target_frame) {
        av_frame_unref(frame);
        continue;
      }
      sws_ctx = sws_getContext(
            frame->width,
            frame->height,
            static_cast<AVPixelFormat>(frame->format),
            frame->width,
            frame->height,
            AV_PIX_FMT_RGB24,
            SWS_BILINEAR,
            nullptr,
            nullptr,
            nullptr);
      if (!sws_ctx) {
        std::cerr << "[ERROR] sws_getContext failed." << std::endl;
        ret = -1;
        break;
      }

      uint8_t* rgb_data[4] = {nullptr};
      int rgb_linesize[4] = {0};

      int rgb_buf_size = av_image_alloc(
        rgb_data,
        rgb_linesize,
        frame->width,
        frame->height,
        AV_PIX_FMT_RGB24,
        1);
      if (rgb_buf_size < 0) {
        std::cerr << "[ERROR] av_image_alloc failed: "
                          << av_err2str_cpp(rgb_buf_size) << std::endl;
        ret = rgb_buf_size;
        break;
      }

      int scaled_height = sws_scale(
        sws_ctx,
        frame->data,
        frame->linesize,
        0,
        frame->height,
        rgb_data,
        rgb_linesize);

      if (scaled_height <= 0) {
        std::cerr << "[ERROR] sws_scale failed, scaled_height="
              << scaled_height << std::endl;
      }

      int non_zero_count = 0;
      for (int y = 0; y < frame->height; ++y) {
        uint8_t* row = rgb_data[0] + y * rgb_linesize[0];
        for (int x = 0; x < frame->width; ++x) {
          if (row[0] != 0) {
            non_zero_count++;
            break;
          }
        }
      }
      std::cout << "[INFO] non_zero_rows=" << non_zero_count << " rgb_linesize=" << rgb_linesize[0] << std::endl;

      // if (!save_ppm("frame.ppm", rgb_data[0], rgb_linesize[0], frame->width, frame->height)) {
      //   std::cerr << "[ERROR] save_ppm failed." << std::endl;
      //   av_freep(&rgb_data[0]);
      //   ret = -1;
      //   break;
      // }

      std::cout << "[INFO] saved frame to frame.ppm" << std::endl;

      av_freep(&rgb_data[0]);
      saved = true;
      av_frame_unref(frame);
    }
  }

  sws_freeContext(sws_ctx);
  av_packet_free(&pkt);
  av_frame_free(&frame);
  avcodec_free_context(&dec_ctx);
  avformat_close_input(&fmt_ctx);

  return saved ? 0 : -1;
}