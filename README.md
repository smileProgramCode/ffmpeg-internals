# ffmpeg-cmake-build

用 CMake 集成并从源码构建 FFmpeg 最新代码的工程。

## 依赖(Ubuntu/Debian)

```bash
sudo apt update
sudo apt install -y git cmake build-essential pkg-config nasm
```

## 构建与运行

```bash
cmake -B build
cmake --build build -j           # 首次会克隆+编译 FFmpeg,需要几分钟
./build/ffinfo_demo test.mp4
```

## 选项

| 选项 | 默认 | 说明 |
|------|------|------|
| `FFMPEG_GIT_TAG` | 空(master) | FFmpeg 的 git tag/分支,如 `n7.1` |
| `FFMPEG_ENABLE_SHARED` | ON | ON=动态库,OFF=静态库 |

示例:
```bash
cmake -B build -DFFMPEG_GIT_TAG=n7.1 -DFFMPEG_ENABLE_SHARED=OFF
cmake --build build -j
```

## 自定义 FFmpeg 功能

在 `cmake/BuildFFmpeg.cmake` 的 `FFMPEG_CONFIGURE_FLAGS` 里加参数,如:
- `--enable-gpl --enable-libx264`(需先装 libx264)
- `--disable-everything --enable-decoder=h264`(精简体积)