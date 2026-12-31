#include "PleoComponent.h"

#include "Actor.h"
#include "Engine.h"
#include "GameEvent.h"
#include "ResourceKey.h"
#include "Scene.h"
#include "SceneData.h"
#include "Serializer.h"
#include "Texture.h"
#include "VideoConsumer.h"
#include "VideoManager.h"
#include "World.h"

namespace engine {

static inline bbool IsLoaded(const TextureReference& x) { return x.Get() && x.Get()->IsLoaded(); }

void PleoComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void PleoComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponentTemplate::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializePath(NULL, m_path);
    serializer.SerializeString(NULL, m_audio);
    serializer.SerializeS32(NULL, m_playsAtStart);
    serializer.SerializeS32(NULL, m_unk38);
    serializer.SerializeS32(NULL, m_unk3C);
    serializer.SerializeS32(NULL, m_loops);
    serializer.SerializeS32(NULL, m_unk40);
    serializer.SerializeS32(NULL, m_unk48);
    serializer.SerializeString(NULL, m_channel);
    serializer.SerializeS32(NULL, m_unk4C);
    serializer.SerializeS32(NULL, m_sendsEnd);
    serializer.SerializePath(NULL, m_filePath);
    serializer.SerializeId(NULL, m_type);
}

void PleoComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void PleoComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializePath(NULL, m_path);
    serializer.SerializeString(NULL, m_channel);
}

PleoComponent::PleoComponent() : m_clock(NULL), m_isPlayWanted(0), m_scene(0), m_state(State_Closed) {}

void PleoComponent::Load(u32 mode)
{
    if (!GetTemplate()->GetFilePath().IsDefault())
        m_file = m_actor->LoadResource(ResourceType_PleoDashMpd, GetTemplate()->GetFilePath());
}

void PleoComponent::Unload()
{
    if (m_file.Get())
    {
        if (!GetTemplate()->m_filePath.IsDefault())
            m_actor->ReleaseResource(m_file);
    }
    m_file.Clear();
}

void PleoComponent::Start()
{
    m_scene = m_actor->GetWorld()->GetFirstScene()->GetHandle().GetValue();
    m_isPlayWanted = GetTemplate()->m_playsAtStart;
    m_clock = new (MemoryId_Video) GameVideoClock;
    if (GetTemplate()->m_filePath.IsDefault())
    {
        UpdateInfo();
        Singleton<SceneDataManager>::s_instance->Add<VideoInfo>(m_scene, &m_info);
    }
    g_engine.m_events->AddListener(EventPlayMovie::c_id, this);
    m_actor->AddListener(EventPlayMovie::c_id, this);
    Singleton<VideoManager>::s_instance->Add(this);
}

void PleoComponent::Stop()
{
    Singleton<VideoManager>::s_instance->Remove(this);
    g_engine.m_events->RemoveListener(EventPlayMovie::c_id, this);
    if (GetTemplate()->m_filePath.IsDefault())
        Singleton<SceneDataManager>::s_instance->Remove<VideoInfo>(m_scene);
    StopPlaying();
    Close();
    while (!IsClosed())
    {
        Update(0.0f);
        Singleton<VideoManager>::s_instance->Update(0.0f);
        Sleep(1);
    }
    delete m_clock;
    m_clock = NULL;
}

void PleoComponent::Unk8C()
{
    if (!GetTemplate()->m_filePath.IsDefault())
    {
        UpdateInfo();
        Singleton<SceneDataManager>::s_instance->Add<VideoInfo>(m_scene, &m_info);
    }
}

void PleoComponent::Unk88()
{
    if (!GetTemplate()->m_filePath.IsDefault())
        Singleton<SceneDataManager>::s_instance->Remove<VideoInfo>(m_scene);
}

void PleoComponent::Update(f32 time)
{
    if (CanOpen() && m_isPlayWanted)
    {
        if (m_state == State_Closed)
            Open(0.0, 0.0);
        if (IsReady())
        {
            m_state = State_Ready;
            Play();
            m_isPlayWanted = 0;
        }
    }
    if (m_state != State_Closed)
    {
        if ((m_player.IsStarving() || g_unkD870->GetUnk654268() >= 2) && !m_clock->IsPaused())
        {
            m_clock->Pause();
            m_player.GetConsumer()->PauseSound();
        }
        else if (m_clock->IsPaused() && !m_player.IsStarving() && g_unkD870->GetUnk654268() < 2)
        {
            m_clock->Resume();
            m_player.GetConsumer()->ResumeSound();
        }
        if (!GetTemplate()->m_loops && GetTemplate()->m_sendsEnd && m_state == State_Playing && IsAtEnd())
        {
            EventMovieEnd event;
            g_engine.m_events->Send(&event);
            StopPlaying();
        }
        m_player.Update(0.0);
        if (m_player.IsClosed())
            m_state = State_Closed;
    }
}

bbool PleoComponent::CanOpen() const
{
    if (g_unkD870->m_unkBC)
        return 0;
    bbool result = 1;
    if (m_file.Get() && !IsLoaded(m_file))
        result = 0;
    return result;
}

void PleoComponent::Open(f64 start, f64 end)
{
    if (m_state == State_Closed)
    {
        UpdateInfo();
        f32 unk = 0.0f;
        m_clock->Reset(unk);
        m_player.Init(m_clock, GetInfo());
        m_player.Open(start, end);
        m_state = State_Opening;
    }
}

bbool PleoComponent::IsReady() { return m_player.IsReady(); }

void PleoComponent::Play()
{
    if (m_state == State_Ready)
    {
        m_player.Play();
        m_state = State_Playing;
    }
}

void PleoComponent::StopPlaying()
{
    if (m_state == State_Playing)
    {
        m_player.Stop();
        m_state = State_Ready;
    }
    m_isPlayWanted = 0;
}

void PleoComponent::Close()
{
    if (m_state == State_Opening || m_state == State_Ready)
    {
        m_player.Close();
        m_state = State_Closing;
    }
}

bbool PleoComponent::IsClosed() const { return m_state == State_Closed && m_player.IsClosed(); }

const VideoInfo& PleoComponent::GetInfo() const { return m_info; }

bbool PleoComponent::IsAtEnd() const { return m_player.IsAtEnd(); }

void PleoComponent::UpdateInfo()
{
    m_info.m_hasAlpha = GetTemplate()->m_unk40;
    m_info.m_channel = !m_channel.IsEmpty() ? m_channel : GetTemplate()->m_channel;
    m_info.m_loadsFirst = GetTemplate()->m_unk38;
    m_info.m_path = !m_path.IsDefault() ? m_path : GetTemplate()->m_path;
    m_info.m_audio = GetTemplate()->m_unk48;
    m_info.m_loops = GetTemplate()->m_loops;
    m_info.m_downloads = GetTemplate()->m_unk4C;
    m_info.m_soundType = GetTemplate()->m_type;
    if (!m_audio.IsEmpty())
        m_info.m_url = m_audio;
    else
        m_info.m_url = GetTemplate()->m_audio;
    m_info.m_file = m_file.Get() ? static_cast<videodecoder::MPD*>(m_file.Get()->GetData()) : NULL;
}

PleoComponent::~PleoComponent() {}

}  // namespace engine
