#include "PleoTextureGraphicComponent.h"

#include "Actor.h"
#include "Engine.h"
#include "Scene.h"
#include "SceneData.h"
#include "Serializer.h"
#include "VideoManager.h"
#include "World.h"

namespace engine {

void PleoTextureGraphicComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void PleoTextureGraphicComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    MaterialGraphicComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeString(NULL, m_channel);
}

PleoTextureGraphicComponent::PleoTextureGraphicComponent() : m_scene(0), m_channelFlag(SceneChannel_Main), m_userCount(0) {}

void PleoTextureGraphicComponent::SetMaterial(const Material& x)
{
    MaterialGraphicComponent::SetMaterial(x);
    m_mesh.SetBlendMode(2);
}

void PleoTextureGraphicComponent::Load(u32 mode) { MaterialGraphicComponent::Load(mode); }

void PleoTextureGraphicComponent::Start() { Register(); }

void PleoTextureGraphicComponent::Stop()
{
    MaterialGraphicComponent::Stop();
    Unregister();
}

void PleoTextureGraphicComponent::Unk64()
{
    if (GetTemplate()->m_isShownWhenActive)
        Singleton<VideoManager>::s_instance->Show(this);
}

void PleoTextureGraphicComponent::Unk68()
{
    if (GetTemplate()->m_isShownWhenActive)
        Singleton<VideoManager>::s_instance->Hide(this);
}

void PleoTextureGraphicComponent::ReceiveEvent(GameEvent* event) { MaterialGraphicComponent::ReceiveEvent(event); }

u32 PleoTextureGraphicComponent::GetChannel() const
{
    if (!m_channel.IsEmpty())
        return StringId(m_channel).Get();
    return GetTemplate()->GetChannel();
}

void PleoTextureGraphicComponent::StartBrick(u32 id)
{
    if (m_userCount == 0)
        Singleton<VideoManager>::s_instance->Show(this);
    ++m_userCount;
}

void PleoTextureGraphicComponent::StopBrick(u32 id)
{
    --m_userCount;
    if (m_userCount == 0)
        Singleton<VideoManager>::s_instance->Hide(this);
}

void PleoTextureGraphicComponent::Register()
{
    if (!IsChannel(StringId("NoChannel").Get()))
    {
        if (GetTemplate()->m_usesSceneChannel)
        {
            m_scene = m_actor->GetWorld()->GetFirstScene()->GetHandle().GetValue();
            m_channelFlag = GetChannelFlag();
            if (!Singleton<SceneDataManager>::s_instance->GetChannelUser(m_scene, m_channelFlag))
                Singleton<SceneDataManager>::s_instance->SetChannelUser(m_scene, m_channelFlag, this);
        }
        Singleton<VideoManager>::s_instance->Add(this);
    }
}

void PleoTextureGraphicComponent::Unregister()
{
    if (!IsChannel(StringId("NoChannel").Get()))
    {
        if (GetTemplate()->m_usesSceneChannel)
        {
            SceneDataManager* manager = Singleton<SceneDataManager>::s_instance;
            if (manager->GetChannelUser(m_scene, m_channelFlag) == this)
                Singleton<SceneDataManager>::s_instance->RemoveChannelUser(m_scene, m_channelFlag, this);
        }
        Singleton<VideoManager>::s_instance->Remove(this);
    }
}

u32 PleoTextureGraphicComponent::GetChannelFlag() const
{
    StringId preview0("Preview0");
    if (GetChannel() == preview0.Get())
        return SceneChannel_Preview0;
    StringId preview1("Preview1");
    if (GetChannel() == preview1.Get())
        return SceneChannel_Preview1;
    StringId preview2("Preview2");
    if (GetChannel() == preview2.Get())
        return SceneChannel_Preview2;
    StringId preview3("Preview3");
    if (GetChannel() == preview3.Get())
        return SceneChannel_Preview3;
    StringId player0("Player0");
    if (GetChannel() == player0.Get())
        return SceneChannel_Player0;
    StringId player1("Player1");
    if (GetChannel() == player1.Get())
        return SceneChannel_Player1;
    StringId player2("Player2");
    if (GetChannel() == player2.Get())
        return SceneChannel_Player2;
    StringId player3("Player3");
    if (GetChannel() == player3.Get())
        return SceneChannel_Player3;
    return SceneChannel_Main;
}

void PleoTextureGraphicComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void PleoTextureGraphicComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    MaterialGraphicComponent_Template::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeString(NULL, m_channel);
    serializer.SerializeS32(NULL, m_isShownWhenActive);
    serializer.SerializeS32(NULL, m_usesSceneChannel);
}

PleoTextureGraphicComponent_Template::PleoTextureGraphicComponent_Template() :
    m_channel("MainChannel"), m_isShownWhenActive(0), m_usesSceneChannel(1)
{
}

PleoTextureGraphicComponent_Template::~PleoTextureGraphicComponent_Template() {}

PleoTextureGraphicComponent::~PleoTextureGraphicComponent() {}

}  // namespace engine
