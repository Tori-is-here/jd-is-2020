#ifndef VIDEODECODER_DECODER_WEBM_MEMORY_H
#define VIDEODECODER_DECODER_WEBM_MEMORY_H

namespace videodecoder {

// Make the codec and the parser use the decoder's memory functions
void InitWebMMemory();
void ShutdownWebMMemory();

}  // namespace videodecoder

#endif
