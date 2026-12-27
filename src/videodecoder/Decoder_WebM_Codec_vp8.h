#ifndef VIDEODECODER_DECODER_WEBM_CODEC_VP8_H
#define VIDEODECODER_DECODER_WEBM_CODEC_VP8_H

#include "vpx/vpx_decoder.h"

namespace videodecoder {

struct ImagePlane {
    int m_stride;
    unsigned int m_width;
    unsigned int m_height;
};

struct Image {
    ImagePlane m_planes[4];
    unsigned char* m_data[4];
};

struct CodecConfig {
    int m_unk0;
    unsigned char m_unk4[8];
};

class Codec_VP8 {
public:
    Codec_VP8();

    bool Init(const vpx_codec_dec_cfg_t* config);
    void Shutdown();
    bool Decode(const unsigned char* data, unsigned int size);
    bool GetFrame(Image* image);

    static void Startup(const CodecConfig& config);
    static void ShutdownLibrary();

private:
    vpx_codec_ctx_t m_codec;
    bool m_initialized;
};

}  // namespace videodecoder

#endif
