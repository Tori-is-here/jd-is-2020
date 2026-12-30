#include "VideoManager.h"

#include "Actor.h"
#include "PleoComponent.h"
#include "../videodecoder/Facade.h"

namespace engine {

VideoManager::VideoManager()
    : m_textures(new (MemoryId_Video) VideoTextures), m_channels(new (MemoryId_Video) VideoChannels(m_textures))
{
    m_components.Reserve(12);
}

VideoManager::~VideoManager()
{
    m_components.clear();
    delete m_channels;
    m_channels = NULL;
    delete m_textures;
    m_textures = NULL;
}

void VideoManager::Create()
{
    VideoManager* manager = new (MemoryId_Thread) VideoManager;
    videodecoder::Facade::Create(&manager->m_memory, &manager->m_threads, &manager->m_logger);
    videodecoder::FacadeParams params;
    SetDefaults(params);
    videodecoder::Facade::GetInstance()->Init(params);
}

void VideoManager::Shutdown()
{
    videodecoder::Facade::GetInstance()->Shutdown();
    videodecoder::Facade::Destroy();
}

void VideoManager::Update(f32 time)
{
    Vector<PleoComponent*>::Iterator i = m_components.begin();
    Vector<PleoComponent*>::Iterator end = m_components.end();
    for (; i != end; ++i)
    {
        PleoComponent* x = *i;
        if (x->IsOpen() && x->GetActor() && !x->GetActor()->GetUnk8_8())
            x->Update(time);
    }
    videodecoder::Facade::GetInstance()->Update();
    m_channels->Update(time);
}

void VideoManager::SetLogLevel(u32 x)
{
    m_logger.SetLevel(x);
}

void VideoManager::Draw()
{
    m_channels->Draw();
}

void VideoManager::WaitForClosedVideos()
{
    GetDecoder()->WaitForRemovedClips();
}

void VideoManager::AddPlayer(StringId channel, VideoConsumer* x)
{
    m_channels->Add(channel, x);
}

void VideoManager::RemovePlayer(const StringId& channel, VideoConsumer* x)
{
    m_channels->Remove(channel, x);
}

void VideoManager::ShowPlayer(const StringId& channel, VideoConsumer* x)
{
    m_channels->Show(channel, x);
}

void VideoManager::HidePlayer(const StringId& channel, VideoConsumer* x)
{
    m_channels->Hide(channel, x);
}

void VideoManager::Add(PleoTextureGraphicComponent* x)
{
    m_textures->Add(x);
}

void VideoManager::Remove(PleoTextureGraphicComponent* x)
{
    m_textures->Remove(x);
}

void VideoManager::Show(PleoTextureGraphicComponent* x)
{
    m_textures->Show(x);
}

void VideoManager::Hide(PleoTextureGraphicComponent* x)
{
    m_textures->Hide(x);
}

videodecoder::Facade* VideoManager::GetDecoder() const
{
    return videodecoder::Facade::GetInstance();
}

void VideoManager::SetAlpha(StringId channel, f32 alpha)
{
    m_textures->SetAlpha(channel, alpha);
}

void VideoManager::Zoom(const StringId& channel, const Vec2& position, f32 zoom, f32 aspect)
{
    m_textures->Zoom(channel, position, zoom, aspect);
}

void VideoManager::Add(PleoComponent* x)
{
    if (x)
        m_components.push_back(x);
}

void VideoManager::Remove(PleoComponent* x)
{
    if (x)
    {
        Vector<PleoComponent*>::Iterator i = m_components.begin();
        Vector<PleoComponent*>::Iterator last = m_components.end();
        while (i != last && *i != x)
            ++i;
        if (i != m_components.end())
        {
            *i = m_components.back();
            m_components.pop_back();
        }
    }
}

}  // namespace engine
