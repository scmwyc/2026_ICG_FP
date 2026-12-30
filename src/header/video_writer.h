#pragma once
#include <string>
#include <cstdint>
// Writes an H.264 .mp4. Windows: Media Foundation (part of Windows, no extra program needed), macOS / Linux: ffmpeg (must be installed)
class VideoWriter {
public:
    bool open(const std::string& path, int w, int h, int fps, int bitrate);
    bool frame(const uint8_t* bgra);        // bottom row first, as returned by glReadPixels
    bool close();
private:
    void* writer = nullptr; unsigned long stream = 0; int w = 0, h = 0, fps = 0; long long n = 0;
};
