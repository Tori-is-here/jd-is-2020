#include "Factory.h"
#include "Decoder_WebM.h"
#include "Decoder_WebM_Memory.h"
#include "Memory.h"

namespace videodecoder {

Factory::Factory(const CodecConfig& config)
{
    InitWebMMemory();
    Codec_VP8::Startup(config);
}

Factory::~Factory()
{
    Codec_VP8::ShutdownLibrary();
    ShutdownWebMMemory();
}













Decoder* Factory::CreateDecoder(const VideoClipInfo& info, const DecoderConfig* config, Clock* clock, InStream* stream)
{
    Decoder* decoder;
    if (info.m_type == VideoClipType_WebM)
        decoder = new (Alloc(sizeof(Decoder_WebM), GetDefaultAlignment(), __FILE__, __LINE__, MemoryTag_Cache)) Decoder_WebM(clock, stream, info, config);
    else
        decoder = NULL;
    return decoder;
}

}  // namespace videodecoder
