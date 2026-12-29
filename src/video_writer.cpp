#include "header/video_writer.h"
#ifdef _WIN32
#ifndef WINVER
#define WINVER 0x0A00
#define _WIN32_WINNT 0x0A00
#endif
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <cstring>
#include <iostream>

#define TRY(x) { HRESULT hr = (x); if (FAILED(hr)) { std::cerr << "video: " #x " failed 0x" << std::hex << hr << std::dec << std::endl; return false; } }

bool VideoWriter::open(const std::string& path, int w_, int h_, int fps_, int bitrate) {
    w = w_; h = h_; fps = fps_; n = 0;
    CoInitializeEx(nullptr, COINIT_MULTITHREADED); TRY(MFStartup(MF_VERSION, MFSTARTUP_FULL));
    std::wstring wp(path.size() + 1, 0); wp.resize(MultiByteToWideChar(CP_ACP, 0, path.c_str(), (int)path.size(), &wp[0], (int)wp.size()));
    IMFSinkWriter* sw = nullptr; TRY(MFCreateSinkWriterFromURL(wp.c_str(), nullptr, nullptr, &sw)); writer = sw;
    IMFMediaType *out, *in; TRY(MFCreateMediaType(&out)); TRY(MFCreateMediaType(&in));
    IMFMediaType* both[2] = {out, in};
    for (auto t : both) {
        t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video); t->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
        MFSetAttributeSize(t, MF_MT_FRAME_SIZE, w, h); MFSetAttributeRatio(t, MF_MT_FRAME_RATE, fps, 1); MFSetAttributeRatio(t, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
    }
    out->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264); out->SetUINT32(MF_MT_AVG_BITRATE, bitrate); out->SetUINT32(MF_MT_MPEG2_PROFILE, 100);
    in->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32); in->SetUINT32(MF_MT_DEFAULT_STRIDE, (UINT32)(-w * 4));
    TRY(sw->AddStream(out, &stream)); TRY(sw->SetInputMediaType(stream, in, nullptr)); TRY(sw->BeginWriting());
    out->Release(); in->Release(); return true;
}
bool VideoWriter::frame(const uint8_t* bgra) {
    IMFMediaBuffer* b; IMFSample* s; BYTE* d; DWORD size = w * h * 4;
    TRY(MFCreateMemoryBuffer(size, &b)); TRY(b->Lock(&d, nullptr, nullptr)); memcpy(d, bgra, size); b->Unlock(); b->SetCurrentLength(size);
    TRY(MFCreateSample(&s)); s->AddBuffer(b);
    s->SetSampleTime(n * 10000000LL / fps); s->SetSampleDuration(10000000LL / fps); n++;
    TRY(((IMFSinkWriter*)writer)->WriteSample(stream, s)); s->Release(); b->Release(); return true;
}
bool VideoWriter::close() { TRY(((IMFSinkWriter*)writer)->Finalize()); ((IMFSinkWriter*)writer)->Release(); MFShutdown(); return true; }
#else
#include <iostream>
bool VideoWriter::open(const std::string&, int, int, int, int) { std::cerr << "--record is only available on Windows" << std::endl; return false; }
bool VideoWriter::frame(const uint8_t*) { return false; }
bool VideoWriter::close() { return false; }
#endif
