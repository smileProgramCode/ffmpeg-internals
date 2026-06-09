#include <iostream>
#include <string>
#include <iomanip>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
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

static void print_duration(int64_t duration) {
    if (duration == AV_NOPTS_VALUE) {
        std::cout << "unknown";
        return;
    }

    int64_t total_seconds = duration / AV_TIME_BASE;
    int64_t hours = total_seconds / 3600;
    int64_t minutes = (total_seconds % 3600) / 60;
    int64_t seconds = total_seconds % 60;

    std::cout << std::setfill('0')
              << std::setw(2) << hours << ":"
              << std::setw(2) << minutes << ":"
              << std::setw(2) << seconds;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <input media file>" << std::endl;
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

    std::cout << "================ Media Summary ================" << std::endl;
    std::cout << "Input file: " << input_file << std::endl;
    std::cout << "Format    : " << (fmt_ctx->iformat ? fmt_ctx->iformat->name : "unknown") << std::endl;
    std::cout << "Duration  : ";
    print_duration(fmt_ctx->duration);
    std::cout << std::endl;
    std::cout << "Streams   : " << fmt_ctx->nb_streams << std::endl;
    std::cout << "================================================" << std::endl;

    av_dump_format(fmt_ctx, 0, input_file, 0);

    std::cout << "\n================ Stream Details ================" << std::endl;

    for (unsigned int i = 0; i < fmt_ctx->nb_streams; ++i) {
        AVStream* stream = fmt_ctx->streams[i];
        AVCodecParameters* codecpar = stream->codecpar;

        std::cout << "\n[Stream #" << i << "]" << std::endl;
        std::cout << "Type       : " << media_type_to_string(codecpar->codec_type) << std::endl;
        std::cout << "Codec ID   : " << codecpar->codec_id << std::endl;

        const AVCodec* codec = avcodec_find_decoder(codecpar->codec_id);
        std::cout << "Codec Name : " << (codec ? codec->name : "unknown") << std::endl;

        std::cout << "Time Base  : "
                  << stream->time_base.num << "/"
                  << stream->time_base.den << std::endl;

        if (codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
            std::cout << "Width      : " << codecpar->width << std::endl;
            std::cout << "Height     : " << codecpar->height << std::endl;
            std::cout << "Format     : " << codecpar->format << std::endl;
        } else if (codecpar->codec_type == AVMEDIA_TYPE_AUDIO) {
            std::cout << "Sample Rate: " << codecpar->sample_rate << std::endl;
            std::cout << "Channels   : " << codecpar->ch_layout.nb_channels << std::endl;
            std::cout << "Format     : " << codecpar->format << std::endl;
        }
    }

    std::cout << "\n================================================" << std::endl;

    avformat_close_input(&fmt_ctx);
    fmt_ctx = nullptr;

    return 0;
}