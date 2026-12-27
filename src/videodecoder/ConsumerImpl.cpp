#include "ConsumerImpl.h"

namespace videodecoder {

ConsumerImpl::ConsumerImpl() : m_profiler(NULL)
{
}











bool ConsumerImpl::BindConsumer(const ImageFormat& imageFormat, int unk30, const AudioFormat& audioFormat,
                                Decoder* decoder, Clock* clock, const PlaybackRange& range)
{
    if (!m_cmdQueue.IsFull())
    {
        ConsumerCommand command(ConsumerCommand_Bind, imageFormat, unk30, audioFormat, decoder, clock, range);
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




bool ConsumerImpl::Query(int what, const void* arg)
{
    if (!m_cmdQueue.IsFull())
    {
        ConsumerCommand command(ConsumerCommand_Query, what, arg);
        m_cmdQueue.push(command);
        return true;
    }

    DECODER_ERROR("m_cmdQueue full!");
    return false;
}

ClientProfiler* ConsumerImpl::SetProfiler(ClientProfiler* profiler)
{
    ClientProfiler* old = m_profiler;
    m_profiler = profiler;
    return old;
}

ClientProfiler* ConsumerImpl::GetProfiler() const
{
    return m_profiler;
}

}  // namespace videodecoder
