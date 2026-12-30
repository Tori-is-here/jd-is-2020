#ifndef VIDEODECODER_DECODERLIST_H
#define VIDEODECODER_DECODERLIST_H

#include "DecoderCommandExecutor.h"

namespace videodecoder {

// A decoder with the thread that runs its commands
struct DecoderListEntry {
    void Create(DecoderHandle handle, Decoder* decoder, unsigned int processor, int unk8, int priority);
    void Destroy();

    DecoderHandle m_handle;
    Decoder* m_decoder;
    DecoderCommandExecutor* m_executor;
};

typedef std::vector<DecoderListEntry, Allocator<DecoderListEntry, MemoryTag_Decoder> > DecoderList;

}  // namespace videodecoder

#endif
