#include "VideoChannel.h"

#include "Memory.h"
#include "VideoTextures.h"

namespace engine {

VideoChannel::VideoChannel(StringId id) : m_id(id), m_shown(NULL), m_format(VideoConsumer::c_noFormat)
{
    m_consumers.Reserve(4);
    FillMemory(m_pictures, 0, sizeof(m_pictures));
}

VideoChannel::~VideoChannel() {}

void VideoChannel::Add(VideoConsumer* x)
{
    m_consumers.push_back(x);
}

void VideoChannel::Remove(VideoConsumer* x)
{
    Vector<VideoConsumer*>::Iterator i = m_consumers.begin();
    Vector<VideoConsumer*>::Iterator end = m_consumers.end();
    while (i != end && *i != x)
        ++i;
    if (i != m_consumers.end())
        m_consumers.erase(i);
    if (m_consumers.size() == 0)
    {
        DestroyPictures(x);
        m_format = VideoConsumer::c_noFormat;
    }
}

void VideoChannel::Show(VideoConsumer* x, VideoTextures* textures)
{
    if (m_shown != x)
    {
        if (m_shown)
            textures->Unbind(m_id);
        m_shown = x;
        if (m_shown)
            textures->Bind(m_id, x->GetMaterial());
    }
}

void VideoChannel::Hide(VideoConsumer* x, VideoTextures* textures)
{
    if (m_shown == x)
    {
        if (m_shown)
            textures->Unbind(m_id);
        m_shown = NULL;
    }
    x->ReleasePictures(1);
}

void VideoChannel::DestroyPictures(VideoConsumer* x)
{
    while (!m_unusedPictures.empty())
    {
        x->DestroyPicture(m_unusedPictures.front());
        m_unusedPictures.pop_front();
    }
}

VideoConsumer* VideoChannel::FindConsumer()
{
    for (Vector<VideoConsumer*>::Iterator i = m_consumers.begin(); i != m_consumers.end(); ++i)
    {
        VideoConsumer* x = *i;
        if (x->Unk10())
        {
            u32 count = 0;
            for (s32 j = 0; j < c_pictureCount; ++j)
            {
                if (m_pictures[j].m_consumer == x)
                    ++count;
            }
            if (count < x->GetPictureCount(c_pictureCount))
                return x;
        }
    }
    return NULL;
}

void VideoChannel::Draw()
{
    if (m_shown)
        m_shown->Draw();
}

void VideoChannel::Update(f32)
{
    for (Vector<VideoConsumer*>::Iterator i = m_consumers.begin(); i != m_consumers.end(); ++i)
    {
        VideoConsumer* x = *i;
        x->Update();
        for (VideoPicture* picture = x->TakePicture(); picture; picture = x->TakePicture())
        {
            AddUnused(picture);
        }
    }
    if (m_format == VideoConsumer::c_noFormat)
    {
        for (Vector<VideoConsumer*>::Iterator i = m_consumers.begin(); i != m_consumers.end(); ++i)
        {
            VideoConsumer* x = *i;
            if (x->Unk10())
            {
                CreatePictures(x);
                m_format = x->GetFormat();
                break;
            }
        }
    }
    VideoConsumer* x;
    while (!m_unusedPictures.empty() && (x = FindConsumer()) != NULL)
    {
        VideoPicture* picture = m_unusedPictures.front();
        m_unusedPictures.pop_front();
        picture->m_consumer = x;
        x->AddPicture(picture);
        x->SetHasPictures();
    }
}

}  // namespace engine
