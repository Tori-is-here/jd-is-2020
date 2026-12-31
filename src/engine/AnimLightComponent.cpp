#include "AnimLightComponent.h"

#include "Actor.h"
#include "Engine.h"
#include "GfxAdapter.h"
#include "Scene.h"
#include "Serializer.h"
#include "WorldManager.h"

namespace engine {

static const f32 c_frameTime = 1.0f / 60.0f;

void AnimLightComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimLightComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GraphicComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    if (serializer.BeginCondition(flags, Serializer::Condition_Data))
    {
        serializer.SerializeF32(NULL, m_time);
        serializer.SerializeF32(NULL, m_startPosition);
        SerializeMember(serializer, m_set, flags);
        serializer.SerializePath(NULL, m_path);
        serializer.SerializeId(NULL, m_skinName);
        serializer.SerializeId(NULL, m_defaultAnimation);
        if ((flags & 0x1) && !(serializer.m_flags & Serializer::Flag_Unk4))
            ApplySettings();
    }
    serializer.EndCondition();
    if (serializer.BeginCondition(flags, 0xC))
    {
        serializer.SerializeId(NULL, m_next);
        serializer.SerializeU32(NULL, m_nextBlend);
        SerializeVector(serializer, m_playing, flags);
    }
    serializer.EndCondition();
}

void AnimLightComponent::Unk94(bbool& x)
{
    x = 1;
    bbool isValid = m_set.GetSkeleton() != NULL;
    if (isValid)
    {
        String8 missing;
        isValid = m_set.CheckAnimations(&missing);
    }
    if (isValid)
        isValid = m_set.GetTrackCount();
    if (isValid)
    {
        String8 missing;
        isValid = m_set.CheckTextures(&missing);
    }
    if (isValid)
        m_set.IsLoaded();
}

AnimLightComponent::AnimLightComponent()
    : m_meshFormat(0x4005),
      m_mesh(NULL),
      m_unk1E0(0),
      m_frameTime(0.0f),
      m_bounds(Vec2::c_zero, Vec2::c_zero),
      m_offset(0.0f, 0.0f),
      m_nextBlend(-1),
      m_isFlipped(0),
      m_rootBone(-1),
      m_color(Color::White()),
      m_startColor(Color::White()),
      m_endColor(Color::White()),
      m_blendFrames(0.0f),
      m_isLoaded(0),
      m_unk244_1(0),
      m_isShown(1),
      m_unk244_3(0),
      m_isRunning(1),
      m_isLooped(0),
      m_unk244_6(0),
      m_unk244_7(0),
      m_hasPatchBounds(0),
      m_ignoresUnk254(0),
      m_isInView(1),
      m_forceBones(0),
      m_hasBoundActors(0),
      m_unk244_13(0),
      m_unk244_14(0),
      m_time(0.0f),
      m_startPosition(0.0f),
      m_task(NULL),
      m_unk254(0),
      m_scale(Vec2::c_one),
      m_unk284(0),
      m_skin(-1),
      m_unk2A0(0)
{
}

AnimLightComponent::~AnimLightComponent()
{
    m_set.Unload();
    DeleteMeshes();
}

void AnimLightComponent::CopyNames()
{
    m_names = GetTemplate()->m_names;
    for (Vector<NamePair>::Iterator i = m_names.begin(); i != m_names.end(); ++i)
        m_nameMap[i->m_from] = i->m_to;
}

void AnimLightComponent::OnReload()
{
    GraphicComponent::OnReload();
    if (!GetTemplate()->m_keepsAnimations)
        m_playing.clear();
    if (m_playing.size() == 0)
        PlayDefault();
    else
    {
        for (u32 i = 0; i < m_playing.size(); ++i)
            m_playing[i].m_animation.SetSet(&m_set);
    }
}

void AnimLightComponent::Load(u32 mode)
{
    GraphicComponent::Load(mode);
    m_task = new (MemoryId_Animation) AnimationTask;
    m_task->SetUnk4(1);
    m_offset.m_x = 0.0f;
    m_offset.m_y = 0.0f;
    m_set.SetTemplate(&GetTemplate()->m_set);
    m_set.SetTime(m_time);
    m_actor->AddListener(EventReset::c_id, this);
    m_actor->AddListener(EventQueryPosition::c_id, this);
    m_set.SetResources(m_actor->GetResources());
    m_color = GetTemplate()->m_color;
    m_set.Load();
    PlayDefault();
    CopyNames();
    Aabb bounds = m_set.GetBounds();
    if (bounds.IsValid())
    {
        bounds.Scale(GetScale());
        bounds.Rotate(m_actor->GetAngle());
        bounds.Move(reinterpret_cast<const Vec2&>(m_actor->GetPosition()));
        m_actor->AddToBounds(bounds);
    }
    m_set.SetPath(m_path);
}

void AnimLightComponent::Unload()
{
    GraphicComponent::Unload();
    delete m_task;
    m_task = NULL;
}

void AnimLightComponent::ApplySettings()
{
    m_set.SetTime(m_time);
    m_set.SetPath(m_path);
}

void AnimLightComponent::PlayDefault()
{
    if (m_defaultAnimation.IsValid())
        SetNext(m_defaultAnimation, -1);
    else if (GetTemplate()->m_defaultAnimation.IsValid())
        SetNext(GetTemplate()->m_defaultAnimation, -1);
    else if (m_set.GetTrackCount())
        SetNext(m_set.GetTrack(0)->m_definition->m_name, -1);
}

void AnimLightComponent::Unk8C()
{
    m_rootBone = -1;
    Skeleton* skeleton = m_set.GetSkeleton();
    if (m_set.GetTrackCount() && skeleton)
    {
        if (!m_set.CheckAnimations(NULL))
            return;
        if (!m_set.IsLoaded())
            m_set.Load(m_unk288, m_actor->GetResources(), m_template->GetActorTemplate()->GetUnk2C());
        if (m_set.IsLoaded() && m_set.Link())
        {
            if (m_set.HasUnk2142AC())
                m_meshFormat = 7;
            m_hasPatchBounds = m_set.HasPatchBounds();
            m_skin = -1;
            if (!SetSkin(m_skinName))
                SetSkin(GetTemplate()->m_defaultSkin);
            if (m_playing.size() == 0)
                ApplyNext();
            if (m_playing.size() == 0)
            {
                PlayedAnimation animation(&m_set);
                animation.SetTrack(0, m_startPosition);
                AddAnimation(animation, 1.0f, 1);
            }
            else
            {
                ResetFlags();
                for (u32 i = 0; i < m_playing.size(); ++i)
                    UpdateFlags(m_playing[i].m_animation);
            }
            UpdateStates();
            m_isLoaded = 1;
            CreateMesh();
            m_rootBone = FindBone(StringId(0x0A22DD9C));  // Root
            if (m_bounds.IsEmpty() && GetTemplate()->m_boundsPatch.IsValid())
            {
                AnimationResource* animation = m_set.FindAnimation(GetTemplate()->m_boundsPatch);
                if (animation)
                    m_bounds = animation->m_bounds;
            }
            if (m_bounds.IsEmpty())
                m_bounds = Aabb(Vec2(-0.5f, -0.5f), Vec2(0.5f, 0.5f));
        }
    }
}

void AnimLightComponent::CreateMesh()
{
    DeleteMeshes();
    m_mesh = AnimationMesh::New(m_meshFormat, m_blendMode, m_unk14, 0);
    if (GetTemplate()->GetFrontDepth() != GetTemplate()->GetBackDepth())
        m_mesh->m_data.m_unk3C = 0;
    m_mesh->SetFlags(0);
    Vector<AnimationSet::TextureEntry>& textures = m_set.GetTextures();
    u32 i = 0;
    u32 count = textures.size();
    for (; i < count; ++i)
    {
        const Material* material = textures[i].m_material;
        if (material)
            m_mesh->AddMaterial(*material, m_parameters.m_unk10);
    }
    Refresh();
}

bbool AnimLightComponent::UpdateBlend()
{
    AnimationMeshData& data = m_mesh->m_data;
    if (data.m_blend > 0.0f)
    {
        f32 duration = m_blendFrames / 60.0f;
        data.m_blend -= m_frameTime / duration;
        if (data.m_blend <= 0.0f)
        {
            data.StopBlend();
            m_blendFrames = 0.0f;
        }
    }
    return 1;
}

void AnimLightComponent::ApplyNext()
{
    if (m_next.IsValid())
        PlayNext();
}

inline void AnimLightComponent::UpdateColor()
{
    if (!(m_startColor == m_endColor))
    {
        f32 position = m_fadeDuration ? 1.0f - m_fadeTime / m_fadeDuration : 1.0f;
        if (1.0f == position)
            m_color = m_startColor = m_endColor;
        else
            m_color = Mix(m_startColor, m_endColor, position);
    }
}

void AnimLightComponent::Update(f32 time)
{
    GraphicComponent::Update(time);
    m_frameTime = time;
    if (!m_mesh || !m_actor->IsLoaded())
        return;
    m_mesh->m_data.m_bounds = GetCurrentBounds();
    UpdateActorBounds();
    UpdateVisibility();
    if (m_shadow)
    {
        f32 angle = 0.0f;
        if (GetTemplate()->m_turnShadow && m_playing.size())
        {
            u32 root = m_set.GetSkeleton()->GetRootBone();
            if (root < m_mesh->m_data.m_boneCount)
                angle = engine::GetAngle(m_mesh->m_data.m_bones[root].m_xAxis);
        }
        UpdateShadow(time, angle);
    }
    UpdateFade(time);
    UpdateColor();
    if (!UpdateBlend())
        return;
    ApplyNext();
    if (m_isRunning)
        UpdateAnimations(time);
    if (!PrepareMesh())
        return;
    if (NeedsBonesNow())
    {
        AnimationWork::Run(this, 1, 0);
        if (GetTemplate()->m_sendsUpdates)
        {
            EventAnimUpdated event(time);
            m_actor->Send(&event);
        }
        if (!m_unk244_3 && IsVisible())
        {
            m_task->SetWork(AnimationWork(this, 0, IsVisible()));
            Singleton<TaskManager>::s_instance->Add(m_task);
        }
    }
    else
    {
        m_task->SetWork(AnimationWork(this, 1, IsVisible()));
        Singleton<TaskManager>::s_instance->Add(m_task);
        GetUnk30C()->AddAnimation(m_actor->GetHandle(), &m_mesh->m_data);
    }
}

bbool AnimLightComponent::NeedsBonesNow() const
{
    return GetTemplate()->m_needsBonesNow || m_unk244_3 || m_events.GetSize() || m_hasBoundActors;
}

void AnimLightComponent::UpdateMeshBounds()
{
    AnimationMeshData& data = m_mesh->m_data;
    data.m_patchBounds.SetEmpty();
    for (Vector<AnimationState>::Iterator i = data.m_states.begin(); i != data.m_states.end(); ++i)
    {
        AnimationResource* animation = m_set.GetTrack(i->m_track)->m_definition->GetResource();
        if (animation->m_patchBounds.IsValid())
            data.m_patchBounds.Grow(animation->m_patchBounds);
    }
    if (data.m_patchBounds.IsValid())
    {
        data.m_patchBounds.Scale(GetScale());
        if (m_actor->IsFlipped())
            data.m_patchBounds.Flip();
        data.m_patchBounds.Rotate(GetAngle());
        Vec3 position = GetPosition();
        data.m_patchBounds.Move(reinterpret_cast<const Vec2&>(position));
    }
}

bbool AnimLightComponent::PrepareMesh()
{
    if (!m_mesh)
        return 0;
    AnimationMeshData& data = m_mesh->m_data;
    data.m_set = &m_set;
    data.m_position = GetPosition();
    data.m_scale = GetScale();
    bbool flip = !m_actor->IsFlipped();
    if (m_unk244_7)
        flip = !flip;
    if (GetTemplate()->m_isFlipped)
        flip = !flip;
    if (m_isFlipped != flip)
    {
        if (data.m_blend > 0.0f)
            data.StopBlend();
        m_isFlipped = flip;
    }
    data.m_states = m_states;
    data.m_isAsynchronous = !NeedsBonesNow();
    data.m_isFlipped = flip;
    data.m_angle = GetAngle();
    data.m_unk48 = m_unk244_6;
    data.m_format = m_meshFormat;
    data.m_blendMode = m_blendMode;
    data.m_unkD0 = m_unk14;
    data.m_unk50 = GetTemplate()->m_unk1B8;
    data.SetColor(GetTemplate()->m_unk170);
    data.m_parameters = m_parameters;
    data.m_parameters.m_color = data.m_parameters.m_color * m_color;
    data.m_parameters.m_color.m_a *= m_alpha;
    data.m_unk54 = GetTemplate()->m_unk2B4;
    data.m_isHidden = !IsVisible() && !NeedsBones();
    data.m_unk58.Reset();
    if (m_hasPatchBounds)
        UpdateMeshBounds();
    return data.m_states.size();
}

void AnimLightComponent::Refresh()
{
    if (!m_mesh)
        return;
    m_events.Clear();
    if (PrepareMesh())
    {
        m_mesh->m_data.m_isHidden = 0;
        AnimationWork::Run(this, 1, 0);
        if (m_mesh->m_data.m_isAsynchronous)
            m_mesh->m_data.Unk10750();
    }
}

void AnimLightComponent::UpdateAnimations(f32 time)
{
    u32 count = m_playing.size();
    m_events.Clear();
    for (u32 i = 0; i < count; ++i)
    {
        Playing& playing = m_playing[i];
        AnimationTrack* track = playing.m_animation.GetTrack();
        if (track && track->m_definition->GetResource())
        {
            if (!m_unk254 || m_ignoresUnk254)
                playing.m_animation.Update(time, m_events);
        }
    }
    UpdateStates();
}

void AnimLightComponent::SendEvents()
{
    if (!m_events.GetSize() || !m_playing.size())
        return;
    if (!m_playing[0].m_animation.GetTrack())
        return;
    u32 root = m_set.GetSkeleton()->GetRootBone();
    AnimationMesh* mesh = m_mesh;
    AnimationMeshData& data = mesh->m_data;
    if (root >= data.m_boneCount)
        return;
    const Bone& rootBone = data.m_bones[root];
    u32 count = m_events.GetSize();
    for (u32 i = 0; i < count; ++i)
    {
        AnimMarkerEvent* event = m_events[i];
        const Bone& bone = event->m_bone != -1 ? data.m_bones[event->m_bone] : rootBone;
        event->m_position = bone.m_position + RotateBack(Vec2(bone.m_length, 0.0f) + event->m_localPosition, bone.m_angle);
        if (event->GetClassId() == AnimPolylineEvent::c_id)
        {
            AnimPolylineEvent* polylineEvent = static_cast<AnimPolylineEvent*>(event);
            Polyline* polyline = FindPolyline(polylineEvent->GetPolyline(), 1);
            if (!polyline)
                continue;
            u32 pointCount = polyline->m_points.size();
            polylineEvent->SetPoints(m_mesh->m_data.GetPolyline(polylineEvent->GetPolyline(), 1), pointCount);
        }
        event->m_unk4 = reinterpret_cast<const u32&>(m_actor->GetHandle());
        m_actor->Send(event);
    }
}

Aabb AnimLightComponent::GetBounds() const
{
    if (!m_template)
        return Aabb(reinterpret_cast<const Vec2&>(m_actor->GetBounds().GetMin()), reinterpret_cast<const Vec2&>(m_actor->GetBounds().GetMax()));
    Aabb bounds = m_bounds;
    bounds.Scale(GetScale());
    if (m_actor->IsFlipped())
        bounds.Flip();
    bounds.Rotate(GetAngle());
    Vec3 position = GetPosition();
    bounds.Move(reinterpret_cast<const Vec2&>(position));
    return bounds;
}

Aabb AnimLightComponent::GetCurrentBounds() const
{
    Aabb bounds(Vec2::c_zero, Vec2::c_zero);
    bounds.SetEmpty();
    for (const AnimationState* i = m_states.begin(); i != m_states.end(); ++i)
        bounds.Grow(m_set.GetTrack(i->m_track)->m_definition->GetResource()->m_bounds);
    if (!bounds.IsValid())
        return GetBounds();
    bounds.Scale(GetScale());
    if (m_actor->IsFlipped())
        bounds.Flip();
    bounds.Rotate(GetAngle());
    Vec3 position = GetPosition();
    bounds.Move(reinterpret_cast<const Vec2&>(position));
    return bounds;
}

void AnimLightComponent::UpdateActorBounds()
{
    m_actor->AddToBounds(m_mesh->m_data.m_bounds);
}

void AnimLightComponent::UpdateVisibility()
{
    if (m_alpha <= 0.00001f)
    {
        m_isInView = 0;
        return;
    }
    if (NeedsDraw())
    {
        m_isInView = 1;
        return;
    }
    const Box& bounds = m_actor->GetBounds();
    bbool isVisible = 0;
    for (s32 i = 0; i < 2; ++i)
    {
        Vector<View*>& views = GetWorldManager()->GetCells().GetViews(i);
        for (u32 j = 0; j < views.size(); ++j)
        {
            View* view = views[j];
            if (view->m_enabled && view->m_camera)
                isVisible |= view->m_camera->IsVisible(bounds);
        }
    }
    m_isInView = isVisible;
}

Vec2 AnimLightComponent::GetOffset() const
{
    if (IsOnGround())
    {
        Vec2 offset = GetTemplate()->GetOffset() + m_offset;
        offset.m_y -= m_actor->GetRadius();
        return Rotate(offset, GetAngle());
    }
    Vec2 offset = GetTemplate()->GetOffset() + m_offset;
    return Rotate(offset, GetAngle());
}

Bone* AnimLightComponent::GetBone(u32 i)
{
    if (!IsReady())
        return NULL;
    AnimationMeshData& data = m_mesh->m_data;
    if (!data.m_boneCount)
        return NULL;
    if (!IsBoneVisible(i))
        i = m_rootBone;
    return &data.m_bones[i];
}

u32 AnimLightComponent::FindBone(const StringId& name) const
{
    if (!IsReady() || !m_playing.size())
        return -1;
    return m_set.GetSkeleton()->FindBone(name);
}

Polyline* AnimLightComponent::FindPolyline(const StringId& name, bbool unk)
{
    if (!IsReady() || !m_playing.size())
        return NULL;
    Skeleton* skeleton = m_mesh->m_data.m_set->GetSkeleton();
    AnimationMeshData& data = m_mesh->m_data;
    for (Vector<StringId>::Iterator i = data.m_polylines.begin(); i != data.m_polylines.end(); ++i)
    {
        if (name.Get() == i->Get())
        {
            Polyline* polyline;
            if (skeleton->FindPolyline(*i, polyline))
                return polyline;
        }
    }
    return NULL;
}

void AnimLightComponent::Draw(void* view)
{
    if (!m_playing.size() || !IsVisible())
        return;
    if (m_shadow)
        DrawShadow(view);
    AnimationMesh* mesh = m_mesh;
    if (mesh->m_depths.size())
    {
        f32 depth = m_actor->GetDepth();
        f32 scale = GetTemplate()->m_layerDepth;
        if (0.0f == scale)
            scale = 0.0001f;
        u32 index = 0;
        for (Vector<f32>::Iterator i = mesh->m_depths.begin(); i != mesh->m_depths.end(); ++i, ++index)
            DrawLayer(view, index, depth + scale * *i);
    }
    else if (GetTemplate()->GetFrontDepth() != GetTemplate()->GetBackDepth())
    {
        f32 depth = m_actor->GetDepth();
        if (mesh->m_data.m_unk3C)
            DrawLayer(view, 0, depth + GetTemplate()->m_backDepth);
        DrawLayer(view, 1, depth + GetTemplate()->m_frontDepth);
    }
    else if (m_unk38)
        GetGfx()->m_worlds.Unk2AFC4C(view, mesh, GetTemplate()->GetFrontDepth() + m_actor->GetDepth(), m_actor->GetHandle(), m_actor->GetScene()->GetRenderWorld());
    else
        GetGfx()->m_worlds.AddMesh(view, mesh, GetTemplate()->GetFrontDepth() + m_actor->GetDepth(), m_actor->GetHandle(), m_actor->GetScene()->GetRenderWorld());
}

void AnimLightComponent::DrawLayer(void* view, u32 index, f32 depth)
{
    m_layers.SetSize(GetLarger(index + 1, m_layers.size()));
    if (!m_layers[index])
    {
        m_layers[index] = new (MemoryId_Animation) AnimationMeshLayer(m_mesh, index);
        m_layers[index]->SetFlags(m_mesh->GetFlags());
    }
    GetGfx()->m_worlds.AddMesh(view, m_layers[index], depth, m_actor->GetHandle(), m_actor->GetScene()->GetRenderWorld());
}

void AnimLightComponent::Unk88()
{
    DeleteMeshes();
}

bbool AnimLightComponent::IsReady() const
{
    return m_actor && m_mesh && m_actor->IsLoaded();
}

inline bbool AnimLightComponent::GetBonePosition(u32 i, Vec2& position) const
{
    if (!IsReady())
        return 0;
    const AnimationMeshData& data = m_mesh->m_data;
    if (!data.m_boneCount)
        return 0;
    if (!IsBoneVisible(i))
        i = m_rootBone;
    position = data.m_bones[i].m_position;
    return 1;
}

inline bbool AnimLightComponent::GetBonePosition(u32 i, Vec3& position) const
{
    Vec2 place;
    if (!GetBonePosition(i, place))
        return 0;
    const AnimationMeshData& data = m_mesh->m_data;
    if (!data.m_boneCount)
        return 0;
    if (!IsBoneVisible(i))
        i = m_rootBone;
    f32 depth;
    if (data.m_bones[i].m_depth >= 0.0f)
        depth = GetTemplate()->GetFrontDepth() + m_actor->GetDepth();
    else
        depth = m_actor->GetPosition().m_z + GetTemplate()->GetBackDepth();
    position.m_x = place.m_x;
    position.m_y = place.m_y;
    position.m_z = depth;
    return 1;
}

inline bbool AnimLightComponent::GetBoneDirection(u32 i, Vec2& direction) const
{
    if (!IsReady())
        return 0;
    const AnimationMeshData& data = m_mesh->m_data;
    if (!data.m_boneCount)
        return 0;
    if (!IsBoneVisible(i))
        i = m_rootBone;
    direction = data.m_bones[i].m_xAxis * (1.0f / data.m_bones[i].m_scale);
    return 1;
}

void AnimLightComponent::ReceiveEvent(GameEvent* event)
{
    GraphicComponent::ReceiveEvent(event);
    if (DynamicCast<EventReset>(event, EventReset::c_id))
        ResetColor();
    else if (EventShow* show = DynamicCast<EventShow>(event, EventShow::c_id))
        OnShow(show);
    else if (EventQueryPosition* query = DynamicCast<EventQueryPosition>(event, EventQueryPosition::c_id))
    {
        if (query->GetName().IsValid())
        {
            u32 bone = FindBone(query->GetName());
            if (bone != -1)
            {
                Vec3 position;
                Vec2 direction;
                if (GetBonePosition(bone, position) && GetBoneDirection(bone, direction))
                {
                    query->SetPosition(position);
                    query->SetAngle(engine::GetAngle(direction));
                }
            }
        }
    }
}

void AnimLightComponent::ResetColor()
{
    m_startColor = m_endColor = m_color = GetTemplate()->m_color;
}

void AnimLightComponent::OnShow(EventShow* event)
{
    if (event->HasColor())
    {
        m_startColor = m_color;
        m_endColor = event->GetColor();
    }
}

void AnimLightComponent::SetNext(const StringId& name, u32 blend)
{
    m_next = name;
    m_nextBlend = blend;
}

void AnimLightComponent::PlayNext()
{
    StartBlend(m_nextBlend);
    u32 count = m_playing.size();
    for (u32 i = 0; i < count; ++i)
    {
        AnimationTrack* track = m_playing[i].m_animation.GetTrack();
        if (track)
        {
            EventAnimChanged event(track->m_definition->m_name);
            m_actor->Send(&event);
        }
    }
    ClearAnimations();
    s32 track = m_set.FindTrack(m_next);
    if (track != -1)
    {
        PlayedAnimation animation(&m_set);
        animation.SetTrack(track, m_startPosition);
        AddAnimation(animation, 1.0f, 1);
    }
    m_next.Clear();
}

void AnimLightComponent::ClearAnimations()
{
    m_playing.clear();
    ResetFlags();
}

s32 AnimLightComponent::AddAnimation(const StringId& name, f32 weight, bbool unk)
{
    s32 track = m_set.FindTrack(name);
    if (track != -1)
    {
        PlayedAnimation animation(&m_set);
        animation.SetTrack(track, m_startPosition);
        return AddAnimation(animation, weight, unk);
    }
    return -1;
}

void AnimLightComponent::ResetFlags()
{
    m_unk244_6 = 0;
    m_unk244_7 = 0;
    m_isLooped = 0;
    if (m_shadow)
        m_shadow->m_scale = 1.0f;
}

void AnimLightComponent::UpdateFlags(const PlayedAnimation& animation)
{
    const AnimationDefinition* definition = animation.GetTrack()->m_definition;
    m_unk244_6 |= definition->m_unk38;
    definition = animation.GetTrack()->m_definition;
    m_unk244_7 |= definition->m_unk40;
    m_isLooped |= animation.IsLooped();
    if (m_shadow)
        m_shadow->m_scale = animation.GetTrack()->m_definition->m_shadowScale;
}

s32 AnimLightComponent::AddAnimation(const PlayedAnimation& animation, f32 weight, bbool unk)
{
    u32 index = m_playing.size();
    UpdateFlags(animation);
    m_playing.push_back(Playing(animation, weight, unk));
    return index;
}

void AnimLightComponent::UpdateStates()
{
    u32 count = m_playing.size();
    if (count != m_states.size())
        m_states.resize(count);
    Skeleton* skeleton = m_set.GetSkeleton();
    for (u32 i = 0; i < count; ++i)
    {
        const Playing& playing = m_playing[i];
        AnimationState& state = m_states[i];
        if (GetTemplate()->m_isSmooth)
            state.m_time = playing.m_animation.GetTime() / c_frameTime;
        else
            state.m_time = floor(0.5f + playing.m_animation.GetTime() / c_frameTime);
        state.m_track = playing.m_animation.GetTrackIndex();
        state.m_weight = playing.m_weight;
        state.m_unkC = playing.m_unk24;
        if (m_skin >= 0)
            state.m_patches = skeleton->m_patchLists[m_skin];
    }
}

void AnimLightComponent::SetSpeed(f32 x)
{
    u32 count = m_playing.size();
    for (u32 i = 0; i < count; ++i)
        m_playing[i].m_animation.SetSpeed(x);
}

void AnimLightComponent::DeleteMeshes()
{
    for (u32 i = 0; i < m_layers.size(); ++i)
    {
        delete m_layers[i];
        m_layers[i] = NULL;
    }
    m_layers.resize(0);
    delete m_mesh;
    m_mesh = NULL;
}

void AnimLightComponent::SetFrame(AnimationEvents* events, f32 frame)
{
    u32 count = m_playing.size();
    for (u32 i = 0; i < count; ++i)
        m_playing[i].m_animation.SetTime(c_frameTime * frame, events);
}

void AnimLightComponent::Restart()
{
    u32 count = m_playing.size();
    for (u32 i = 0; i < count; ++i)
        m_playing[i].m_animation.Restart(m_startPosition);
}

bbool AnimLightComponent::IsAnyFinished() const
{
    u32 count = m_playing.size();
    for (u32 i = 0; i < count; ++i)
    {
        if (m_playing[i].m_animation.IsFinished())
            return 1;
    }
    return 0;
}

void AnimLightComponent::SetLooped(bbool x)
{
    u32 count = m_playing.size();
    for (u32 i = 0; i < count; ++i)
        m_playing[i].m_animation.SetLooped(x);
}

void AnimLightComponent::StartBlend(u32 frames)
{
    if (IsReady())
    {
        if (frames != -1)
        {
            if (frames)
            {
                m_blendFrames = frames;
                m_mesh->m_data.StartBlend(1.0f);
            }
            else if (m_blendFrames)
            {
                m_mesh->m_data.StopBlend();
                m_blendFrames = 0.0f;
            }
        }
        else
            StartBlend(GetTemplate()->GetBlendFrames());
    }
}

bbool AnimLightComponent::IsBoneVisible(u32 i) const
{
    if (IsVisible() || NeedsBones() || !m_playing.size())
        return 1;
    return m_set.GetSkeleton()->IsBoneVisible(i);
}

Vec2 AnimLightComponent::GetScale() const
{
    Vec2 scale = GetTemplate()->m_scale;
    return m_actor->GetScale() * m_scale * scale;
}

Vec3 AnimLightComponent::GetPosition() const
{
    Vec2 offset = GetOffset();
    return m_actor->GetPosition() + Vec3(offset.m_x, offset.m_y, 0.0f);
}

f32 AnimLightComponent::GetAngle() const
{
    return m_actor->GetAngle() + GetTemplate()->GetAngle();
}

bbool AnimLightComponent::SetSkin(StringId name)
{
    if (!name.IsValid())
        return 0;
    Skeleton* skeleton = m_set.GetSkeleton();
    if (!skeleton)
        return 0;
    s32 i = skeleton->m_patchNames.FindIndex(name);
    if (i >= 0)
        m_skin = skeleton->m_patchNames.m_values[i];
    return m_skin >= 0;
}

void AnimLightComponent::Play(const StringId& name)
{
    SetNext(name, -1);
}

bbool AnimLightComponent::HasFinished()
{
    return IsFinished();
}

bbool AnimLightComponent::IsFinished()
{
    return !m_next.IsValid() && IsAnyFinished();
}

void AnimLightComponent::UnkF4()
{
    UnkF4();
}

u32 AnimLightComponent::GetPlayingCount()
{
    return m_playing.size();
}

void AnimLightComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimLightComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GraphicComponent_Template::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeS32(NULL, m_isOnGround);
    serializer.SerializeS32(NULL, m_isSmooth);
    serializer.SerializeS32(NULL, m_unk1B8);
    serializer.SerializeU32(NULL, m_blendFrames);
    serializer.SerializeId(NULL, m_boundsPatch);
    if (serializer.BeginCondition(flags, 0xC0))
        SerializeMember(serializer, m_set, flags);
    serializer.EndCondition();
    serializer.SerializeId(NULL, m_defaultAnimation);
    serializer.SerializeId(NULL, m_defaultSkin);
    serializer.SerializeColor(NULL, m_color);
    serializer.SerializeS32(NULL, m_isFlipped);
    serializer.SerializeF32(NULL, m_backDepth);
    serializer.SerializeF32(NULL, m_frontDepth);
    serializer.SerializeF32(NULL, m_unk2B4);
    serializer.SerializeF32(NULL, m_layerDepth);
    serializer.SerializeS32(NULL, m_needsBonesNow);
    serializer.SerializeS32(NULL, m_keepsAnimations);
    serializer.SerializeS32(NULL, m_forceBones);
    serializer.SerializeS32(NULL, m_sendsUpdates);
    serializer.SerializeVec2(NULL, m_scale);
    SerializeVector(serializer, m_names, flags);
}

AnimLightComponent_Template::AnimLightComponent_Template()
    : m_isOnGround(0),
      m_isSmooth(0),
      m_unk1B8(1),
      m_blendFrames(0),
      m_color(Color::White()),
      m_isFlipped(0),
      m_backDepth(0.0f),
      m_frontDepth(0.0f),
      m_unk2B4(0.0f),
      m_layerDepth(0.0f),
      m_needsBonesNow(0),
      m_keepsAnimations(0),
      m_forceBones(0),
      m_sendsUpdates(0),
      m_scale(Vec2::c_one)
{
}

bbool AnimLightComponent_Template::Load(bbool unk)
{
    bbool result = GraphicComponent_Template::Load(unk);
    m_set.Load(m_actorTemplate->GetUnk2C());
    return result;
}

void AnimLightComponent_Template::Unload(bbool unk)
{
    GraphicComponent_Template::Unload(unk);
    m_set.Unload();
}

}  // namespace engine
