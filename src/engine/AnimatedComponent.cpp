#include "AnimatedComponent.h"

#include "Actor.h"
#include "Engine.h"
#include "Serializer.h"

namespace engine {

// a at 0, b at 1
inline Vec3 Mix(const Vec3& a, const Vec3& b, f32 position)
{
    return a + position * (b - a);
}

// x, or low if it is less
inline f32 LimitLow(f32 x, const f32& low) { return Max(x, low); }

void AnimatedComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimatedComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    AnimLightComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

void AnimatedComponent::Unk94(bbool& x)
{
    AnimLightComponent::Unk94(x);
}

AnimatedComponent::AnimatedComponent()
    : m_unk2CC(NULL),
      m_tree(NULL),
      m_bone(-1),
      m_followsBone(0),
      m_bonePosition(Vec3::c_zero),
      m_target(Vec3::c_zero),
      m_followTime(0.0f),
      m_followDuration(0.0f),
      m_isFollowStarted(0),
      m_unk338(0)
{
}

AnimatedComponent::~AnimatedComponent()
{
    if (m_tree)
        delete m_tree;
}

void AnimatedComponent::Load(u32 mode)
{
    AnimLightComponent::Load(mode);
    m_inputs.resize(GetTemplate()->m_inputs.size());
    for (u32 i = 0; i < m_inputs.size(); ++i)
    {
        ActorInput& input = m_inputs[i];
        const ActorInput::Description& description = GetTemplate()->m_inputs[i];
        input.Init(description);
    }
    if (!m_unk2D0.size())
    {
        for (u32 i = 0; i < c_unk2D0Count; ++i)
            m_unk2D0.push_back(Unk2D0());
    }
    BlendTreeInitContext<AnimationTreeResult> context(m_inputs, 1);
    m_tree = GetTemplate()->CreateTree();
    m_tree->Init(context, &GetTemplate()->m_tree);
    m_actor->AddListener(EventReset::c_id, this);
    m_actor->AddListener(EventSetFloatInput::c_id, this);
    m_actor->AddListener(EventSetUintInput::c_id, this);
}

void AnimatedComponent::PlayDefault()
{
    if (!m_nextNode.IsValid())
    {
        if (m_defaultAnimation.IsValid())
            SetNext(m_defaultAnimation, -1);
        else if (GetTemplate()->m_defaultAnimation.IsValid())
            SetNext(GetTemplate()->m_defaultAnimation, -1);
        else if (m_tree && m_tree->GetNodeCount())
            SetNext(m_tree->GetNodeName(0), -1);
        else if (GetTemplate()->m_tree.GetNodeCount())
            SetNext(GetTemplate()->m_tree.GetNode(0)->GetName(), -1);
    }
    else
        SetNext(m_nextNode, -1);
}

void AnimatedComponent::SetNext(const StringId& name, u32 blend)
{
    m_nextNode = m_node = name;
}

void AnimatedComponent::ReceiveEvent(GameEvent* event)
{
    AnimLightComponent::ReceiveEvent(event);
    if (event->IsClass(EventReset::c_id))
        m_followsBone = 0;
    else if (EventSetFloatInput* input = DynamicCast<EventSetFloatInput>(event, EventSetFloatInput::c_id))
        SetInput(input->GetName(), input->GetValue());
    else if (EventSetUintInput* input = DynamicCast<EventSetUintInput>(event, EventSetUintInput::c_id))
        SetInput(input->GetName(), input->GetValue());
}

void AnimatedComponent::Unk8C()
{
    AnimLightComponent::Unk8C();
    m_bone = FindBone(StringId(0x0117AC92));
    AnimationTreeResult::Context context(m_set);
    m_tree->Start(context);
}

bbool AnimatedComponent::UpdateBlend()
{
    if (m_unk2CC && m_frameTime && !m_unk338)
        m_unk2CC->Unk0C();
    return AnimLightComponent::UpdateBlend();
}

bbool AnimatedComponent::OnBonesUpdated()
{
    if (m_followsBone)
        FollowBone();
    return 1;
}

void AnimatedComponent::ApplyNext()
{
    if (m_nextNode.IsValid())
    {
        m_tree->SetNode(m_nextNode);
        m_nextNode.Clear();
    }
}

void AnimatedComponent::UpdateAnimations(f32 time)
{
    if (m_unk254)
    {
        AnimLightComponent::UpdateAnimations(time);
        return;
    }
    m_oldNames.Clear();
    GetNames(m_tree->GetResult(), m_oldNames);
    if (time || !m_states.size())
        m_tree->Update(time, m_inputs);
    if (m_tree->GetBlend() != -1)
        StartBlend(m_tree->GetBlend());
    const AnimationTreeResult& result = m_tree->GetResult();
    m_newNames.Clear();
    GetNames(result, m_newNames);
    u32 oldCount = m_oldNames.GetSize();
    for (u32 i = 0; i < oldCount; ++i)
    {
        const StringId& name = m_oldNames[i];
        if (!m_newNames.Contains(name))
        {
            EventAnimChanged event(name);
            m_actor->Send(&event);
        }
    }
    u32 count = result.GetCount();
    m_events.Clear();
    ClearAnimations();
    for (u32 i = 0; i < count; ++i)
    {
        const AnimationTreeResult::Entry& entry = result[i];
        AddAnimation(*entry.m_animation, entry.m_weight, entry.m_unk1C);
        if (entry.m_sendsEvents)
        {
            u32 eventCount = entry.m_events.GetSize();
            for (u32 j = 0; j < eventCount; ++j)
                m_events.Add(entry.m_events[j]);
        }
    }
    UpdateStates();
}

inline void AnimatedComponent::GetBonePlace(Vec3& position) const
{
    if (!IsReady())
        return;
    const AnimationMeshData& data = m_mesh->m_data;
    if (m_bone == -1 || !data.m_boneCount)
        return;
    Vec2 place;
    place = data.m_bones[m_bone].m_position;
    Vec3 result(place, m_actor->GetDepth());
    position = result;
}

void AnimatedComponent::FollowBone()
{
    if (m_isFollowStarted)
    {
        GetBonePlace(m_bonePosition);
        m_isFollowStarted = 0;
    }
    m_followTime = LimitLow(m_followTime - m_frameTime, 0.0f);
    f32 amount = 1.0f - m_followTime / m_followDuration;
    amount = Clamp(amount, 0.0f, 1.0f);
    Vec3 target = Mix(m_bonePosition, m_target, amount);
    Vec3 position;
    GetBonePlace(position);
    Vec3 move = target - position;
    static_cast<Pickable*>(m_actor)->MoveTo(m_actor->GetPosition() + move);
    Skeleton* skeleton = m_set.GetSkeleton();
    skeleton->Move(&m_mesh->m_data.m_bones, move, &m_mesh->m_data.m_unk58, !IsVisible() && !NeedsBones());
    m_mesh->m_data.m_position = GetPosition();
}

void AnimatedComponent::GetNames(const AnimationTreeResult& result, SmallVector<StringId, 1, 5>& names)
{
    u32 count = result.GetCount();
    for (u32 i = 0; i < count; ++i)
    {
        AnimationTrack* track = result[i].m_animation->GetTrack();
        names.Add(track->m_definition->m_name);
    }
}

void AnimatedComponent::Restart()
{
    const AnimationTreeResult* result = &m_tree->GetResult();
    if (result)
    {
        u32 count = result->GetCount();
        for (u32 i = 0; i < count; ++i)
            (*result)[i].m_animation->GoToStart();
    }
}

void AnimatedComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimatedComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    AnimLightComponent_Template::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    if (serializer.BeginCondition(flags, 0xC0))
    {
        SerializeVector(serializer, m_inputs, flags);
        SerializeMember(serializer, m_tree, flags);
    }
    serializer.EndCondition();
}

AnimatedComponent_Template::AnimatedComponent_Template()
    : m_archive(0)
{
    m_isOnGround = 1;
}

bbool AnimatedComponent_Template::Load(bbool unk)
{
    bbool result = AnimLightComponent_Template::Load(unk);
    result &= m_tree.Load(m_actorTemplate->GetPath());
    AnimationTree tree;
    tree.Build(&m_tree);
    {
        BlockSerializer serializer;
        serializer.m_factory = &g_engine.m_unk80->m_treeFactory;
        serializer.Init(&m_archive, 0, NULL);
        tree.Serialize(serializer, 0x80);
        serializer.Finish();
    }
    return result;
}

void AnimatedComponent_Template::Unload(bbool unk)
{
    AnimLightComponent_Template::Unload(unk);
    m_tree.Unload();
    m_archive.Clear();
}

AnimationTree* AnimatedComponent_Template::CreateTree() const
{
    Archive archive(m_archive.GetData(), m_archive.GetSize());
    BlockSerializer serializer;
    serializer.m_factory = &g_engine.m_unk80->m_treeFactory;
    serializer.Init(&archive, 0, NULL);
    AnimationTree* tree = serializer.m_memory.New<AnimationTree>();
    tree->Serialize(serializer, 0x40);
    return tree;
}

}  // namespace engine
