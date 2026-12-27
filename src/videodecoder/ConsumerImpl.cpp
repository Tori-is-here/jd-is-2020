#include "Consumer.h"

namespace videodecoder {

ConsumerImpl::ConsumerImpl() : m_unk3978(NULL)
{
}











bool ConsumerImpl::BindConsumer(const FrameBuffers& buffers, int unk30, const FrameSize& size, int unk40,
                                int unk44, const PlaybackRange& range)
{
    if (!m_cmdQueue.IsFull())
    {
        ConsumerCommand command(ConsumerCommand_Bind, buffers, unk30, size, unk40, unk44, range);
        m_cmdQueue.push(command);
        return true;
    }

    DECODER_ERROR("m_cmdQueue full!");
    return false;
}




bool ConsumerImpl::UnbindConsumer()
{
    if (!m_cmdQueue.IsFull())
    {
        ConsumerCommand command(ConsumerCommand_Unbind);
        m_cmdQueue.push(command);
        return true;
    }

    DECODER_ERROR("m_cmdQueue full!");
    return false;
}




bool ConsumerImpl::Seek(int position)
{
    if (!m_cmdQueue.IsFull())
    {
        ConsumerCommand command(ConsumerCommand_Seek, position);
        m_cmdQueue.push(command);
        return true;
    }

    DECODER_ERROR("m_cmdQueue full!");
    return false;
}




bool ConsumerImpl::Query(int unk0, int unk4)
{
    if (!m_cmdQueue.IsFull())
    {
        ConsumerCommand command(ConsumerCommand_Query, unk0, unk4);
        m_cmdQueue.push(command);
        return true;
    }

    DECODER_ERROR("m_cmdQueue full!");
    return false;
}

void* ConsumerImpl::SetUnk3978(void* value)
{
    void* old = m_unk3978;
    m_unk3978 = value;
    return old;
}

void* ConsumerImpl::GetUnk3978() const
{
    return m_unk3978;
}

}  // namespace videodecoder
