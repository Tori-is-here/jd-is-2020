#include "VideoChannels.h"

#include "Memory.h"
#include "VideoChannel.h"

namespace engine {

VideoChannels::VideoChannels(VideoTextures* textures) : m_textures(textures)
{
    m_channels.Reserve(4);
}

void VideoChannels::Add(StringId id, VideoConsumer* x)
{
    VideoChannel* channel;
    Vector<VideoChannel*>::Iterator i = m_channels.begin();
    Vector<VideoChannel*>::Iterator end = m_channels.end();
    StringId value = id;
    while (i != end && !((*i)->GetId() == value))
        ++i;
    if (i == m_channels.end())
    {
        channel = new (MemoryId_Video) VideoChannel(id);
        m_channels.push_back(channel);
    }
    else
        channel = *i;
    channel->Add(x);
}

void VideoChannels::Remove(StringId id, VideoConsumer* x)
{
    Vector<VideoChannel*>::Iterator i = m_channels.begin();
    Vector<VideoChannel*>::Iterator end = m_channels.end();
    StringId value = id;
    while (i != end && !((*i)->GetId() == value))
        ++i;
    if (i != m_channels.end())
    {
        VideoChannel* channel = *i;
        if (channel->IsShown(x))
            channel->Hide(x, m_textures);
        channel->Remove(x);
        if (channel->IsEmpty())
        {
            delete channel;
            m_channels.erase(i);
        }
    }
}

void VideoChannels::Show(StringId id, VideoConsumer* x)
{
    Vector<VideoChannel*>::Iterator i = m_channels.begin();
    Vector<VideoChannel*>::Iterator end = m_channels.end();
    StringId value = id;
    while (i != end && !((*i)->GetId() == value))
        ++i;
    if (i != m_channels.end())
        (*i)->Show(x, m_textures);
}

void VideoChannels::Hide(StringId id, VideoConsumer* x)
{
    Vector<VideoChannel*>::Iterator i = m_channels.begin();
    Vector<VideoChannel*>::Iterator end = m_channels.end();
    StringId value = id;
    while (i != end && !((*i)->GetId() == value))
        ++i;
    if (i != m_channels.end())
        (*i)->Hide(x, m_textures);
}

void VideoChannels::Draw()
{
    for (Vector<VideoChannel*>::Iterator i = m_channels.begin(); i != m_channels.end(); ++i)
        (*i)->Draw();
}

void VideoChannels::Update(f32 time)
{
    for (Vector<VideoChannel*>::Iterator i = m_channels.begin(); i != m_channels.end(); ++i)
        (*i)->Update(time);
}

}  // namespace engine
