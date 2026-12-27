#ifndef VIDEODECODER_FACTORY_H
#define VIDEODECODER_FACTORY_H

#include "Params.h"

namespace videodecoder {

class Decoder;
class InStream;

// Makes the right decoder for a video
class Factory {
public:
    Factory(const CodecConfig& config);
    ~Factory();

    Decoder* CreateDecoder(const VideoClipInfo& info, const DecoderConfig* config, Clock* clock, InStream* stream);
};

}  // namespace videodecoder

#endif
