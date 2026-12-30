#include "DecoderList.h"

namespace videodecoder {





void DecoderListEntry::Create(DecoderHandle handle, Decoder* decoder, unsigned int processor, int unk8, int priority)
{
    m_handle = handle;
    m_decoder = decoder;
    m_executor = new (Alloc(sizeof(DecoderCommandExecutor), GetDefaultAlignment(), __FILE__, __LINE__, MemoryTag_Decoder))
        DecoderCommandExecutor(decoder, processor, unk8, priority);
}

void DecoderListEntry::Destroy() {
    Delete(m_executor, __FILE__, __LINE__);
    m_executor = NULL;
    m_decoder = NULL;
}

}  // namespace videodecoder
