#ifndef VIDEODECODER_DECODER_WEBM_CODEC_VP8_H
#define VIDEODECODER_DECODER_WEBM_CODEC_VP8_H

#include "Frame.h"
#include "vpx/vpx_decoder.h"

namespace videodecoder {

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
    bool GetFrame(VideoFrame* image);

    static void Startup(const CodecConfig& config);
    static void ShutdownLibrary();

private:
    vpx_codec_ctx_t m_codec;
    bool m_initialized;
};

}  // namespace videodecoder

#endif
