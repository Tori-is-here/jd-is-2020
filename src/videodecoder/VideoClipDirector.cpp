#include "VideoClipDirector.h"
#include "DecoderManager.h"
#include "Log.h"
#include "VideoClip.h"

#include <algorithm>

namespace videodecoder {

struct IsVideoClip {
    IsVideoClip(DecoderHandle handle) : m_handle(handle) {}
    bool operator()(VideoClip* clip) { return clip->GetHandle() == m_handle; }
    DecoderHandle m_handle;
};

VideoClipDirector::VideoClipDirector(DecoderManager* manager) : m_manager(manager) { m_commands.reserve(4); }

VideoClipDirector::~VideoClipDirector() {
    while (!m_clips.empty())
    {
        DecoderHandle handle = (*m_clips.begin())->GetHandle();
        RemoveVideoClip(handle);
    }
    WaitForRemovedClips();
}






DecoderHandle VideoClipDirector::AddVideoClip(const VideoClipParams& params, const DecoderConfig& config, Factory* factory) {
    VideoClip* clip = new (Alloc(sizeof(VideoClip), GetDefaultAlignment(), __FILE__, __LINE__, MemoryTag_VideoClip)) VideoClip(params, config, factory);
    DECODER_ASSERT(clip, "Failed to allocate a video clip!");
    m_clips.push_back(clip);
    DecoderHandle handle = clip->GetHandle();
    m_manager->AddDecoder(handle, clip->GetDecoder());
    return handle;
}





void VideoClipDirector::RemoveVideoClip(DecoderHandle handle)
{
    VideoClipList::iterator i = std::find_if(m_clips.begin(), m_clips.end(), IsVideoClip(handle));
    if (i != m_clips.end())
    {
        m_clips.erase(i);
        VideoClip* clip = GetVideoClip(handle);
        m_removed.push_back(clip);
        clip->Cancel();
        m_manager->RemoveDecoderAsync(handle);
    }
    else
        DECODER_LOG(LogLevel_Low, "Unknown VideoClipId sent to RemoveVideoClip(). Has this clip already been removed?");
}

bool VideoClipDirector::IsVideoClipRemoved(DecoderHandle handle) const
{
    bool removed = std::find_if(m_clips.begin(), m_clips.end(), IsVideoClip(handle)) == m_clips.end();
    return removed && std::find_if(m_removed.begin(), m_removed.end(), IsVideoClip(handle)) == m_removed.end();
}

bool VideoClipDirector::IsVideoClipOpen(DecoderHandle handle) const
{
    bool found = std::find_if(m_clips.begin(), m_clips.end(), IsVideoClip(handle)) != m_clips.end();
    return found && GetVideoClip(handle)->IsOpen();
}

bool VideoClipDirector::IsVideoClipStarving(DecoderHandle handle) const
{
    bool found = std::find_if(m_clips.begin(), m_clips.end(), IsVideoClip(handle)) != m_clips.end();
    return found && GetVideoClip(handle)->IsStarving();
}

void VideoClipDirector::GetError(DecoderHandle handle, DecoderError& error) const
{
    if (std::find_if(m_clips.begin(), m_clips.end(), IsVideoClip(handle)) != m_clips.end())
        GetVideoClip(handle)->GetError(error);
    else
        error = DecoderError(DecoderError::Code_NoClip);
}

















void VideoClipDirector::SeekVideoClip(DecoderHandle handle, double time)
{
    if (std::find_if(m_clips.begin(), m_clips.end(), IsVideoClip(handle)) != m_clips.end())
        m_manager->PushCommand(DecoderCommand(DecoderCommand_Seek, handle, 0.0, time));
    else
        DECODER_LOG(LogLevel_Low, "Unknown VideoClipId sent to SeekVideoClip(). Has this clip already been removed?");
}






void VideoClipDirector::Query(DecoderHandle handle, int what, const void* arg)
{
    if (std::find_if(m_clips.begin(), m_clips.end(), IsVideoClip(handle)) != m_clips.end())
        m_manager->PushCommand(DecoderCommand(DecoderCommand_Query, handle, 0.0, what, arg));
    else
        DECODER_LOG(LogLevel_Low, "Unknown VideoClipId sent to SeekVideoClip(). Has this clip already been removed?");
}



void VideoClipDirector::BindConsumer(DecoderHandle handle, Consumer* consumer) {
    DECODER_ASSERT(consumer, "Invalid input argument (_consumer == 0)");
    if (std::find_if(m_clips.begin(), m_clips.end(), IsVideoClip(handle)) != m_clips.end())
    {
        VideoClip* clip = GetVideoClip(handle);
        clip->SetConsumer(consumer);
        DecoderCommand command(DecoderCommand_SetConsumer, handle, 0.0, consumer);
        m_manager->PushCommand(command);
    }


    else
        DECODER_LOG(LogLevel_Low, "Unknown VideoClipId sent to BindConsumer(). Has this clip already been removed?");
}




void VideoClipDirector::UnbindConsumer(DecoderHandle handle)
{
    if (std::find_if(m_clips.begin(), m_clips.end(), IsVideoClip(handle)) != m_clips.end())
    {
        VideoClip* clip = GetVideoClip(handle);
        clip->SetConsumer(NULL);
        DecoderCommand command(DecoderCommand_RemoveConsumer, handle);
        m_manager->PushCommand(command);
    }
    else
        DECODER_LOG(LogLevel_Low, "Unknown VideoClipId sent to UnbindConsumer(). Has this clip already been removed?");
}

void VideoClipDirector::Update()
{
    DestroyRemovedClips();
    UpdateClips();
}

void VideoClipDirector::WaitForRemovedClips()
{
    while (!m_removed.empty())
    {
        m_manager->Update();
        DestroyRemovedClips();
    }
}

void VideoClipDirector::PauseAll()
{
    VideoClipList::iterator i = m_clips.begin();
    VideoClipList::iterator end = m_clips.end();
    for (; i != end; ++i)
    {
        DecoderHandle handle = (*i)->GetHandle();
        DecoderCommand command(DecoderCommand_Pause, handle);
        m_manager->PushCommand(command);
    }
}

void VideoClipDirector::ResumeAll()
{
    VideoClipList::iterator i = m_clips.begin();
    VideoClipList::iterator end = m_clips.end();
    for (; i != end; ++i)
    {
        DecoderHandle handle = (*i)->GetHandle();
        DecoderCommand command(DecoderCommand_Resume, handle);
        m_manager->PushCommand(command);
    }
}










void VideoClipDirector::DestroyRemovedClips()
{
    VideoClipList::iterator i = m_removed.begin();
    VideoClipList::iterator end = m_removed.end();
    VideoClipList::iterator out = i;
    for (; i != end; ++i)
    {
        DecoderHandle handle = (*i)->GetHandle();
        if (m_manager->IsDecoderRemoved(handle))
            Delete(*i, __FILE__, __LINE__);
        else
            *out++ = *i;
    }
    m_removed.erase(out, m_removed.end());
}

void VideoClipDirector::UpdateClips()
{
    VideoClipList::iterator i = m_clips.begin();
    VideoClipList::iterator end = m_clips.end();
    for (; i != end; ++i)
    {
        m_commands.clear();
        (*i)->Update(m_commands);
        if (!m_commands.empty())
        {
            CommandList::const_iterator command(m_commands.begin().base());
            CommandList::const_iterator last(m_commands.end().base());
            for (; command != last; ++command)
                m_manager->PushCommand(*command);
        }
    }
}

}  // namespace videodecoder
