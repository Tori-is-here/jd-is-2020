#include "SubSceneActor.h"
#include "CellTree.h"

#include "Engine.h"
#include "Serializer.h"
#include "World.h"

namespace engine {

void SubSceneActor::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SubSceneActor::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Actor::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializePath(NULL, m_path);
    if ((flags & 0xC0) && !(serializer.m_flags & Serializer::Flag_Unk4))
        Pickable::Unk18();
    if ((flags & 0xC0) && !(serializer.m_flags & Serializer::Flag_Unk4))
        UpdatePath();
    serializer.SerializeS32(NULL, m_isEmbedded);
    serializer.SerializeS32(NULL, m_isSinglePiece);
    serializer.SerializeS32(NULL, m_isDepthForced);
    serializer.SerializeS32(NULL, m_directPicking);
    serializer.SerializeS32(NULL, m_ignoreSave);
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_viewType));
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(ViewType_Unk0, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(ViewType_Unk1, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(ViewType_All, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(ViewType_None, NULL);
    serializer.EndEnum();
    if (serializer.BeginCondition(flags, 0xC0))
    {
        if (m_isEmbedded)
            SerializeOptional(serializer, m_subScene, flags);
    }
    serializer.EndCondition();
    if (serializer.BeginCondition(flags, 0x30))
    {
        SerializeOptional(serializer, m_binding, flags);
        serializer.SerializeString(NULL, m_name);
    }
    serializer.EndCondition();
}

SubSceneActor::SubSceneActor()
    : m_isEmbedded(0), m_ignoreSave(0), m_isSinglePiece(0), m_subScene(NULL), m_viewType(ViewType_All),
      m_isDepthForced(0), m_directPicking(1), m_sceneBounds(Box())
{
}

SubSceneActor::~SubSceneActor()
{
    delete m_subScene;
    m_subScene = NULL;
}

void SubSceneActor::Unload(bbool unk)
{
    Actor::Unload(unk);
    if (m_subScene)
    {
        m_subScene->Unload();
        delete m_subScene;
        m_subScene = NULL;
    }
}

void SubSceneActor::Start(bbool unk)
{
    Actor::Start(unk);
    if (m_subScene && !m_subScene->IsStarted())
        m_subScene->Start();
    UpdateBounds();
}

void SubSceneActor::Stop(bbool unk)
{
    Actor::Stop(unk);
    if (m_subScene)
        m_subScene->Stop();
}

void SubSceneActor::Update(f32 time)
{
    Actor::Update(time);
    if (m_isSinglePiece)
        UpdateBounds();
    AddToBounds(m_sceneBounds);
}

void SubSceneActor::UpdatePath()
{
    Path path = g_engine.m_unkF4->Unk241AA4(m_path);
    m_path = path;
}

void SubSceneActor::Load(u32 mode)
{
    Actor::Load(mode);
    SetUpdateMode(0);
    Scene* scene = GetSubScene();
    if (scene)
    {
        SetSubScene(scene);
        scene->Unk3370B4();
    }
    UpdateBounds();
}

void SubSceneActor::SetSubScene(Scene* scene)
{
    m_path = scene->GetPath();
    m_subScene = scene;
    scene->SetHolder(this);
    World* world = GetWorld();
    if (world)
        world->AddScene(scene);
    if (m_scene)
    {
        if (m_loaded && !scene->IsLoaded())
            scene->Load();
        if (m_started && !scene->IsStarted())
            scene->Start();
        bbool active = m_active;
        if (active != scene->IsActive())
        {
            if (active)
                scene->Activate();
            else
            {
                scene->Unk3367C0();
                scene->Deactivate();
            }
        }
    }
}

Scene* SubSceneActor::GetSubScene() const
{
    return m_subScene;
}

String8 SubSceneActor::GetDisplayName() const
{
    if (!m_path.IsDefault())
        return m_path.GetNameWithoutExtension();
    return m_name;
}

void SubSceneActor::OnMoved(const Vec3& from)
{
    MoveObjects(m_position - from, 0);
}

void SubSceneActor::OnDepthChanged(f32 from)
{
    Actor::OnDepthChanged(from);
    MoveObjects(Vec3(0.0f, 0.0f, m_position.m_z - from), 0);
}

void SubSceneActor::OnTurned(f32 from)
{
    TurnObjects(m_angle - from, 0, NULL);
}

void SubSceneActor::OnScaleChanged(const Vec2& from)
{
    Actor::OnScaleChanged(from);
    ScaleObjects(SubtractEach(m_scale, from), 0);
}

void SubSceneActor::Unk84()
{
    Actor::Unk84();
    FlipObjects();
}

void SubSceneActor::MoveObjects(const Vec3& change, bbool initial)
{
    if (Vec3::c_zero == change)
        return;
    Scene* scene = GetSubScene();
    if (!scene)
        return;
    for (u32 i = 0; i < scene->GetObjects().size(); ++i)
    {
        Pickable* object = scene->GetObjects()[i];
        if (initial)
            object->SetPosition(object->GetInitialScenePosition() + change, 1, 0, 0);
        else
            object->MoveTo(object->GetPosition() + change);
    }
}

void SubSceneActor::TurnObjects(f32 change, bbool initial, const Vec3* center)
{
    if (0.0f == change)
        return;
    Scene* scene = GetSubScene();
    if (!scene)
        return;
    Vec3 own = m_position;
    if (!center)
        center = &own;
    for (u32 i = 0; i < scene->GetObjects().size(); ++i)
    {
        Pickable* object = scene->GetObjects()[i];
        Vec3 place;
        if (initial)
            place = object->GetInitialScenePosition();
        else
            place = object->GetPosition();
        Vec3 position = place - *center;
        f32 cos, sin;
        SinCos(cos, sin, change);
        f32 x = position.m_x;
        position.m_x = cos * x - sin * position.m_y;
        position.m_y = x * sin + cos * position.m_y;
        position += *center;
        if (initial)
        {
            object->SetPosition(position, 1, 0, 0);
            object->SetAngle(change + object->GetInitialSceneAngle(), 1, 0);
        }
        else
        {
            object->MoveTo(position);
            object->TurnTo(change + object->GetAngle());
        }
    }
}

void SubSceneActor::ScaleObjects(const Vec2& change, bbool initial)
{
    if (Vec2::c_zero == change)
        return;
    Scene* scene = GetSubScene();
    if (!scene)
        return;
    const Vec2 ratio = m_scale / SubtractEach(m_scale, change);
    for (u32 i = 0; i < scene->GetObjects().size(); ++i)
    {
        Pickable* object = scene->GetObjects()[i];
        if (object->GetType() == Type_Actor)
        {
            ActorBinding* binding = static_cast<Actor*>(object)->GetBinding();
            if (binding)
            {
                u32 mode = binding->GetScaleMode();
                if (mode == ActorBinding::ScaleMode_Unk0 || mode == ActorBinding::ScaleMode_Unk2)
                    continue;
            }
        }
        Vec2 initialScale = object->GetInitialSceneScale();
        object->SetScale(initialScale);
        Vec2 position = object->GetPosition2();
        ToLocal(position);
        position.m_x *= ratio.m_x;
        position.m_y *= ratio.m_y;
        ToWorld(position);
        object->MoveTo(position);
    }
}

void SubSceneActor::SendToAll(GameEvent* event)
{
    Send(event);
    EventTeleport* teleport = DynamicCast<EventTeleport>(event, EventTeleport::c_id);
    if (teleport)
    {
        EventTeleport own(*teleport);
        Scene* scene = m_subScene;
        if (scene)
        {
            u32 count = scene->GetObjects().size();
            for (u32 i = 0; i < count; ++i)
            {
                Pickable* object = scene->GetObjects()[i];
                Actor* actor = DynamicCast<Actor>(object, Actor::c_id);
                if (actor)
                {
                    Vec3 position = actor->GetInitialScenePosition(1);
                    f32 angle = actor->GetInitialSceneAngle(1);
                    own.SetPlace(position, angle);
                }
                else
                {
                    Vec3 initial = object->GetInitialPosition();
                    f32 depth = initial.m_z;
                    f32 angle = object->GetInitialAngle();
                    Vec2 position;
                    position.Store(reinterpret_cast<const Vec2&>(initial).Load());
                    if (m_flip)
                    {
                        position.m_x = -position.m_x;
                        angle = -angle;
                    }
                    position.m_x *= m_scale.m_x;
                    position.m_y *= m_scale.m_y;
                    position = Rotate(position, m_angle) + GetPosition2();
                    own.SetPlace(Vec3(position.m_x, position.m_y, depth + m_position.m_z), angle + m_angle);
                }
                if (DynamicCast<Actor>(object, Actor::c_id))
                    DynamicCast<Actor>(object, Actor::c_id)->Send(&own);
                else
                    object->OnEvent(&own);
            }
        }
    }
    else
    {
        Scene* scene = m_subScene;
        if (scene)
        {
            const Vector<Pickable*>& objects = scene->GetObjects();
            u32 count = objects.size();
            for (u32 i = 0; i < count; ++i)
            {
                if (DynamicCast<Actor>(objects[i], Actor::c_id))
                    DynamicCast<Actor>(objects[i], Actor::c_id)->Send(event);
                else
                    objects[i]->OnEvent(event);
            }
        }
    }
}

void SubSceneActor::SetDepthForced(bbool x)
{
    m_isDepthForced = x;
}

void SubSceneActor::RemoveUnsavedActors()
{
    if (m_subScene)
        m_subScene->RemoveUnsavedActors();
}

void SubSceneActor::FlipObjects()
{
    Scene* scene = m_subScene;
    if (!scene)
        return;
    for (u32 i = 0; i < scene->GetObjects().size(); ++i)
    {
        Pickable* object = scene->GetObjects()[i];
        Vec3 position = object->GetScenePosition();
        position.m_x = -position.m_x;
        object->SetScenePosition(Vec3(position));
        object->SetSceneAngle(-object->GetSceneAngle());
        object->SetFlip(!object->IsFlipped());
    }
}

void SubSceneActor::Activate()
{
    Actor::Activate();
    if (m_subScene)
        m_subScene->Activate();
    Unk318550();
}

void SubSceneActor::Deactivate()
{
    Actor::Deactivate();
    if (m_subScene)
        m_subScene->Deactivate();
    Unk3185A8();
}

void SubSceneActor::UpdateBounds()
{
    if (!m_subScene)
        return;
    Box bounds(m_position, m_position);
    u32 count = m_subScene->GetObjects().size();
    for (u32 i = 0; i < count; ++i)
        bounds.Add(m_subScene->GetObjects()[i]->GetBounds());
    SetBounds(bounds);
    m_sceneBounds = m_bounds;
}

bbool SubSceneActor::IsInSinglePiece(const Pickable* object)
{
    Scene* scene = object->GetScene();
    if (scene)
    {
        SubSceneActor* holder = scene->GetHolder();
        while (holder)
        {
            if (holder->m_isSinglePiece)
                return 1;
            holder = holder->GetScene()->GetHolder();
        }
    }
    return 0;
}

void SubSceneActor::SetViews(Pickable* object) const
{
    if (DynamicCast<SubSceneActor>(object, SubSceneActor::c_id))
        return;
    Cell* cell = object->GetCell();
    if (cell->GetViews() != Cell::c_allViews)
        return;
    switch (m_viewType)
    {
    case ViewType_None:
        cell->SetViews(0);
        break;
    case ViewType_Unk0:
        cell->SetViews(1);
        break;
    case ViewType_Unk1:
        cell->SetViews(2);
        break;
    default:
        cell->SetViews(Cell::c_allViews);
        break;
    }
}

const Vector<Actor*>& SubSceneActor::GetActors() const
{
    return m_subScene->GetActors();
}

}  // namespace engine
