#ifndef VIDEODECODER_DECODERMANAGER_H
#define VIDEODECODER_DECODERMANAGER_H

#include "DecoderList.h"

namespace videodecoder {

struct DecoderLists {
    DecoderList m_active;
    DecoderList m_removed;
};

// Keeps track of the running decoders. A removed decoder stays in the second
// list until its thread is done.
class DecoderManager {
public:
    DecoderManager();
    ~DecoderManager();

    void AddDecoder(DecoderHandle handle, Decoder* decoder);
    void RemoveDecoderAsync(DecoderHandle handle);
    bool IsDecoderRemoved(DecoderHandle handle);
    bool PushCommand(const DecoderCommand& command);
    void Update();

private:
    void DestroyRemovedDecoders();

    DecoderLists m_lists;
};

}  // namespace videodecoder

#endif
