#include "ProviderPlayable.h"

#include "BrickProviderLibrary.h"

namespace engine {

ProviderPlayable::ProviderPlayable() : m_scene(0), m_channel(SceneChannel_Main), m_provider(NULL), m_brick(0)
{
    Singleton<SceneDataManager>::s_instance->AddListener(this);
}

ProviderPlayable::~ProviderPlayable() { Singleton<SceneDataManager>::s_instance->RemoveListener(this); }

void ProviderPlayable::SetChannel(SceneId scene, s32 channel)
{
    m_provider = Singleton<SceneDataManager>::s_instance->GetChannelUser(scene, channel);
    m_scene = scene;
    m_channel = channel;
}

void ProviderPlayable::ReceiveEvent(GameEvent* event)
{
    EventBrickProvider* change = DynamicCast<EventBrickProvider>(event, EventBrickProvider::c_id);
    if (change->GetScene() == m_scene && m_channel == change->GetChannel())
    {
        if (change->IsRemoved() == 1)
            m_provider = NULL;
        if (change->IsRemoved() == 0)
            m_provider = change->GetUser();
    }
}

void ProviderPlayable::Open(const PlayRange& range, u32 set, Brick* brick)
{
    if (m_provider)
        m_brick = m_provider->OpenBrick(set, m_scene, m_channel, range.m_start, range.m_length, brick);
}

void ProviderPlayable::Seek(Beat beat)
{
    if (m_provider)
        m_provider->SeekBrick(m_brick, beat);
}

bbool ProviderPlayable::IsSeekDone()
{
    if (m_provider)
        return m_provider->IsBrickSeekDone(m_brick);
    return 1;
}

bbool ProviderPlayable::IsReady()
{
    if (m_provider)
        return m_provider->IsBrickReady(m_brick);
    return 1;
}

void ProviderPlayable::Close()
{
    if (m_provider)
        m_provider->CloseBrick(m_brick);
}

bbool ProviderPlayable::IsClosed()
{
    if (m_provider)
        return m_provider->IsBrickClosed(m_brick);
    return 1;
}

void ProviderPlayable::Start()
{
    if (m_provider)
        m_provider->StartBrick(m_brick);
}

void ProviderPlayable::Stop()
{
    if (m_provider)
        m_provider->StopBrick(m_brick);
}

void ProviderPlayable::Update(Beat beat)
{
    if (m_provider)
        m_provider->UpdateBrick(m_brick, beat);
}

}  // namespace engine
