#include "DecoderList.h"

namespace videodecoder {





void DecoderListEntry::Create(DecoderHandle handle, Decoder* decoder, unsigned int priority, int unk8, int unkC)
{
    m_handle = handle;
    m_decoder = decoder;
    m_executor = new (Alloc(sizeof(DecoderCommandExecutor), GetDefaultAlignment(), __FILE__, __LINE__, MemoryTag_Decoder))
        DecoderCommandExecutor(decoder, priority, unk8, unkC);
}

void DecoderListEntry::Destroy() {
    Delete(m_executor, __FILE__, __LINE__);
    m_executor = NULL;
    m_decoder = NULL;
}

}  // namespace videodecoder
