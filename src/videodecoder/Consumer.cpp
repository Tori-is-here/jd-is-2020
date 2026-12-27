#include "Consumer.h"
#include "ConsumerImpl.h"
#include "Memory.h"



namespace videodecoder {

Consumer::Consumer()
{
    m_impl = new (Alloc(sizeof(ConsumerImpl), GetDefaultAlignment(), __FILE__, __LINE__, MemoryTag_Consumer)) ConsumerImpl;
}

Consumer::~Consumer()
{

    Delete(m_impl, __FILE__, __LINE__);
    m_impl = NULL;
}

VideoFrame Consumer::PopFreeVideo()
{
    return m_impl->PopFreeVideo();
}

bool Consumer::IsFreeVideoEmpty()
{
    return m_impl->IsFreeVideoEmpty();
}

void Consumer::PushVideo(const VideoFrame& frame)
{
    m_impl->PushVideo(frame);
}

bool Consumer::IsVideoFull()
{
    return m_impl->IsVideoFull();
}

void Consumer::PushFreeVideo(const VideoFrame& frame)
{
    m_impl->PushFreeVideo(frame);
}

bool Consumer::IsFreeVideoFull()
{
    return m_impl->IsFreeVideoFull();
}

VideoFrame Consumer::PopVideo()
{
    return m_impl->PopVideo();
}

bool Consumer::IsVideoEmpty()
{
    return m_impl->IsVideoEmpty();
}

AudioFrame Consumer::PopFreeAudio()
{
    return m_impl->PopFreeAudio();
}

bool Consumer::IsFreeAudioEmpty()
{
    return m_impl->IsFreeAudioEmpty();
}

void Consumer::PushAudio(const AudioFrame& frame)
{
    m_impl->PushAudio(frame);
}

bool Consumer::IsAudioFull()
{
    return m_impl->IsAudioFull();
}

void Consumer::PushFreeAudio(const AudioFrame& frame)
{
    m_impl->PushFreeAudio(frame);
}

bool Consumer::IsFreeAudioFull()
{
    return m_impl->IsFreeAudioFull();
}

AudioFrame Consumer::PopAudio()
{
    return m_impl->PopAudio();
}

bool Consumer::IsAudioEmpty()
{
    return m_impl->IsAudioEmpty();
}

bool Consumer::BindConsumer(const ImageFormat& imageFormat, int unk30, const AudioFormat& audioFormat, Decoder* decoder,
                            Clock* clock, const PlaybackRange& range)
{
    return m_impl->BindConsumer(imageFormat, unk30, audioFormat, decoder, clock, range);
}

bool Consumer::UnbindConsumer()
{
    return m_impl->UnbindConsumer();
}

bool Consumer::Seek(int position)
{
    return m_impl->Seek(position);
}

bool Consumer::Query(int what, const void* arg)
{
    return m_impl->Query(what, arg);
}








void Consumer::ProcessCommands()
{
    while (!m_impl->IsCommandQueueEmpty())
    {
        ConsumerCommand command = m_impl->PopCommand();
        switch (command.m_type)
        {
        case ConsumerCommand_Bind:
        {
            const ConsumerBinding& binding = command.m_binding;
            OnBind(binding.m_imageFormat, binding.m_unk30, binding.m_audioFormat, binding.m_decoder, binding.m_clock,
                   binding.m_range);
            break;
        }
        case ConsumerCommand_Unbind:
            OnUnbind();
            break;
        case ConsumerCommand_Seek:
            OnSeek(command.m_seek.m_position);
            break;
        case ConsumerCommand_Query:
            OnQuery(command.m_query.m_what, command.m_query.m_arg);
            break;
        default:
            DECODER_ERROR("Unknown command! Code needs update!");
            break;
        }
    }
}

ClientProfiler* Consumer::SetProfiler(ClientProfiler* profiler)
{
    return m_impl->SetProfiler(profiler);
}

ClientProfiler* Consumer::GetProfiler() const
{
    return m_impl->GetProfiler();
}

}  // namespace videodecoder
