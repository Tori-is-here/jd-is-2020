#ifndef VIDEODECODER_DECODER_WEBM_CODEC_VORBIS_H
#define VIDEODECODER_DECODER_WEBM_CODEC_VORBIS_H

#include "Frame.h"

#include <vorbis/codec.h>

namespace videodecoder {

class Codec_Vorbis {
public:
    Codec_Vorbis();

    bool Init(const unsigned char* header, unsigned int size);
    void Shutdown();
    bool Decode(const unsigned char* data, unsigned int size);
    bool GetFrame(AudioFrame* frame);
    bool ReleaseFrame(AudioFrame* frame);
    void OnSeek();

    int GetPacketCount() const { return m_packetCount; }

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
