#ifndef VIDEODECODER_DECODER_WEBM_CODEC_VORBIS_H
#define VIDEODECODER_DECODER_WEBM_CODEC_VORBIS_H

#include <vorbis/codec.h>

namespace videodecoder {

struct AudioFrame {
    int m_unk0;
    int m_unk4;
    float** m_samples;
    int m_sampleCount;
    int m_sampleOffset;
};

class Codec_Vorbis {
public:
    Codec_Vorbis();

    bool Init(const unsigned char* header, unsigned int size);
    void Shutdown();
    bool Decode(unsigned char* data, unsigned int size);
    bool GetFrame(AudioFrame* frame);
    bool ReleaseFrame(AudioFrame* frame);
    void OnSeek();

private:
    ogg_packet m_packet;
    int m_packetCount;
    vorbis_info m_info;
    vorbis_comment m_comment;
    vorbis_dsp_state m_dsp;
    vorbis_block m_block;
    bool m_initialized;
};

}  // namespace videodecoder

#endif
