#include "Mesh3DComponent.h"

#include "Actor.h"
#include "Engine.h"
#include "PathVector.h"
#include "Quaternion.h"
#include "Scene.h"
#include "Serializer.h"
#include "Texture.h"

namespace engine {

// Is added before a division
static const f32 c_epsilon = 0.00001f;
static const s32 c_noTrack = -1;

inline Vec4 operator+(const Vec4& a, const Vec4& b)
{
    Vec4 result;
    result.m_x = a.m_x + b.m_x;
    result.m_y = a.m_y + b.m_y;
    result.m_z = a.m_z + b.m_z;
    result.m_w = a.m_w + b.m_w;
    return result;
}
inline Vec4 operator-(const Vec4& a, const Vec4& b)
{
    return NewVec4(a.m_x - b.m_x, a.m_y - b.m_y, a.m_z - b.m_z, a.m_w - b.m_w);
}

inline bbool Contains(const Vector<TextureReference>& references, const Texture* x)
{
    u32 count = references.size();
    for (u32 i = 0; i < count; ++i)
    {
        if (references[i].Get() == x)
            return 1;
    }
    return 0;
}

// The length is about 1, or 0
inline void NormalizeFast(Vec3& x)
{
    f32 scale = ReciprocalSqrt(c_epsilon + x.GetSquaredLength());
    x.m_x *= scale;
    x.m_y *= scale;
    x.m_z *= scale;
}
inline Vec3 GetNormalizedFast(const Vec3& x) { return x * ReciprocalSqrt(c_epsilon + x.GetSquaredLength()); }
inline Vec3 DivideByLength(const Vec3& x)
{
    Vec3 result;
    f32 length = c_epsilon + x.GetLength();
    result.m_x = x.m_x / length;
    result.m_y = x.m_y / length;
    result.m_z = x.m_z / length;
    return result;
}

// The angle between two vectors whose length is 1
inline f32 GetAngleBetween(const Vec3& a, const Vec3& b)
{
    f32 cos = Dot(a, b);
    if (cos > 1.0f)
        return 0.0f;
    if (cos < -1.0f)
        return 3.1415927f;
    return acos(cos);
}

inline void SetRotation(Matrix44& result, const Quaternion& q)
{
    f32 x2 = q.m_x + q.m_x;
    f32 y2 = q.m_y + q.m_y;
    f32 z2 = q.m_z + q.m_z;
    f32 yy = y2 * q.m_y;
    f32 zz = z2 * q.m_z;
    f32 xy = y2 * q.m_x;
    f32 xz = z2 * q.m_x;
    f32 yz = z2 * q.m_y;
    f32 wx = q.m_w * x2;
    f32 wy = q.m_w * y2;
    f32 wz = q.m_w * z2;
    result.m_rows[3].m_x = 0.0f;
    result.m_rows[3].m_y = 0.0f;
    result.m_rows[3].m_z = 0.0f;
    result.m_rows[3].m_w = 1.0f;
    result.m_rows[0].m_x = 1.0f - yy - zz;
    result.m_rows[1].m_y = 1.0f - x2 * q.m_x - zz;
    result.m_rows[2].m_z = 1.0f - x2 * q.m_x - yy;
    result.m_rows[1].m_x = xy - wz;
    result.m_rows[0].m_y = xy + wz;
    result.m_rows[2].m_x = xz + wy;
    result.m_rows[0].m_z = xz - wy;
    result.m_rows[2].m_y = yz - wx;
    result.m_rows[1].m_z = yz + wx;
    result.m_rows[0].m_w = 0.0f;
    result.m_rows[1].m_w = 0.0f;
    result.m_rows[2].m_w = 0.0f;
}

void Mesh3DComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Mesh3DComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GraphicComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    if (serializer.BeginCondition(flags, Serializer::Condition_Data))
    {
        serializer.SerializeF32(NULL, m_depthScale);
        SerializeVector(serializer, m_materials, flags);
        serializer.SerializePath(NULL, m_modelPath);
        SerializePaths(serializer, m_modelPaths);
        serializer.SerializePath(NULL, m_skeletonPath);
        serializer.SerializePath(NULL, m_animationPath);
        SerializePaths(serializer, m_animationPaths);
        SerializeMember(serializer, m_set, flags);
        serializer.SerializeId(NULL, m_defaultNode);
        serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_player.m_mode));
        if (serializer.m_flags & Serializer::Flag_Unk2)
        {
            serializer.DescribeEnumValue(Animation3DPlayer::Mode_Cine, "Cine");
            serializer.DescribeEnumValue(Animation3DPlayer::Mode_Contracted, "Contracted");
            serializer.DescribeEnumValue(Animation3DPlayer::Mode_Expanded, "Expanded");
            serializer.DescribeEnumValue(Animation3DPlayer::Mode_ExpandedAffectPos, "ExpandedAffectPos");
        }
        serializer.EndEnum();
        serializer.SerializeMatrix44(NULL, m_initialRotation);
    }
    serializer.EndCondition();
}

Mesh3DComponent::Mesh3DComponent()
{
    m_frameTime = 1.0f / 60.0f;
    m_depthScale = 0.0f;
    m_transform.SetIdentity();
    m_moved.SetIdentity();
    m_angleX = 0.0f;
    m_angleY = 0.0f;
    m_hasMatrices = 0;
    m_tree = NULL;
    m_initialRotation.SetIdentity();
    m_rotation = Matrix44::MakeIdentity();
    m_canReach = 0;
}

Mesh3DComponent::~Mesh3DComponent()
{
    if (m_tree)
        delete m_tree;
}

void Mesh3DComponent::Load(u32 mode)
{
    GraphicComponent::Load(mode);
    LoadMaterials();
    LoadModel();
    LoadModels();
    LoadSkeleton();
    LoadAnimation();
    LoadAnimations();
    m_inputs.resize(GetTemplate()->m_inputs.size());
    for (u32 i = 0; i < m_inputs.size(); ++i)
    {
        ActorInput& input = m_inputs[i];
        const ActorInput::Description& description = GetTemplate()->m_inputs[i];
        input.Init(description);
    }
    m_set.Init(&GetTemplate()->m_set);
    m_set.AddOwn();
    BlendTreeInitContext<Animation3DTreeResult> context(m_inputs, 1);
    m_tree = GetTemplate()->CreateTree();
    m_tree->Init(context, &GetTemplate()->m_tree);
    const Aabb& minBounds = GetTemplate()->m_minBounds;
    Aabb scaled(minBounds.GetMin(), minBounds.GetMax(), m_actor->GetScale(), m_actor->GetPosition2());
    Aabb bounds(m_actor->GetPosition2());
    bounds.Add(scaled);
    m_actor->AddToBounds(bounds);
    m_actor->AddListener(EventUnk0A63C099::c_id, this);
    m_actor->AddListener(EventQueryPosition::c_id, this);
    m_rotation = m_initialRotation;
}

void Mesh3DComponent::Unload()
{
    GraphicComponent::Unload();
    UnloadMaterials();
    ReleaseModel();
    ReleaseModels();
    ReleaseSkeleton();
    ReleaseAnimation();
    ReleaseAnimations();
    ModelData::Clear(m_mesh.m_mesh);
}

void Mesh3DComponent::Unk8C()
{
    Texture* model = m_model.Get();
    if (model && model->GetModelData())
    {
        static_cast<ModelData*>(model->GetModelData())->InitMesh(m_mesh.m_mesh, 0);
        LoadMeshMaterials(model, m_mesh.m_mesh, m_materials, GetTemplate()->m_materials);
    }
    m_meshes.resize(m_models.size());
    for (u32 i = 0; i < m_models.size(); ++i)
    {
        Texture* model = m_models[i].Get();
        Mesh& mesh = m_meshes[i].m_mesh;
        if (model && model->GetModelData())
        {
            static_cast<ModelData*>(model->GetModelData())->InitMesh(mesh, 0);
            LoadMeshMaterials(model, mesh, m_materials, GetTemplate()->m_materials);
        }
    }
    if (!m_set.IsLoaded())
        m_set.UpdateLoaded();
    Animation3DTreeResult::Context context(m_set);
    m_tree->Start(context);
    SetSkeleton(m_skeleton.Get());
    SetAnimation(m_animation.Get(), 0.0f);
    m_player.SetSources(&m_animations, &m_set, m_tree, &m_inputs);
}

void Mesh3DComponent::Unk88()
{
    ModelData::Clear(m_mesh.m_mesh);
    for (u32 i = 0; i < m_meshes.size(); ++i)
        ModelData::Clear(m_meshes[i].m_mesh);
    m_meshes.clear();
    SetAnimation(NULL, 0.0f);
    SetSkeleton(NULL);
    Mesh3DComponent::SetNode(StringId(""));
}

void Mesh3DComponent::ReceiveEvent(GameEvent* event)
{
    GraphicComponent::ReceiveEvent(event);
    Matrix44 matrix;
    if (EventUnk0A63C099* rotation = DynamicCast<EventUnk0A63C099>(event))
    {
        if (rotation->IsQuestion())
        {
            GetTransform(matrix);
            rotation->SetMatrix(matrix);
        }
        else
        {
            matrix = rotation->GetMatrix();
            matrix.SetPosition(0.0f, 0.0f, 0.0f);
            Matrix44 normalized;
            Normalize(normalized, matrix);
            SetRotation(normalized);
        }
    }
    else if (EventQueryPosition* query = DynamicCast<EventQueryPosition>(event))
    {
        const Skeleton3D* skeleton = m_player.GetSkeleton();
        const StringId& name = query->GetName();
        if (name.IsValid() && skeleton)
        {
            u32 node = skeleton->FindNode(name);
            if (node != -1)
            {
                Matrix44 matrix;
                if (GetNodeMatrix(node, matrix))
                {
                    query->SetPosition(GetXyz(matrix[3]));
                    Vec2 direction = reinterpret_cast<const Vec2&>(GetXyz(matrix[2]));
                    direction.Normalize();
                    query->SetAngle(GetAngle(direction));
                }
            }
        }
    }
}

void Mesh3DComponent::UnloadMaterials()
{
    if (m_model.IsValid())
        UnloadMeshMaterials(m_model.Get(), m_mesh.m_mesh);
    u32 count = GetSmaller(m_meshes.size(), m_models.size());
    for (u32 i = 0; i < count; ++i)
    {
        if (m_models[i].IsValid())
            UnloadMeshMaterials(m_models[i].Get(), m_meshes[i].m_mesh);
    }
    for (u32 i = 0; i < m_materials.size(); ++i)
        m_materials[i].Unload(m_actor->GetResources());
}

void Mesh3DComponent::LoadMaterials()
{
    for (u32 i = 0; i < m_materials.size(); ++i)
        m_materials[i].Load(m_actor->GetResources());
}

void Mesh3DComponent::ReleaseModel()
{
    if (m_model.IsValid())
    {
        if (!m_modelPath.IsDefault())
            m_actor->ReleaseResource(m_model);
    }
    m_model.Clear();
    ModelData::Clear(m_mesh.m_mesh);
}

void Mesh3DComponent::LoadModel()
{
    if (GetActor() && GetActor()->IsRemoving())
        return;
    if (!m_modelPath.IsDefault())
        m_model = m_actor->LoadResource(7, m_modelPath);
    else if (GetTemplate()->m_model.IsValid())
        m_model = GetTemplate()->m_model;
}

void Mesh3DComponent::ReleaseModels()
{
    for (u32 i = 0; i < m_models.size(); ++i)
    {
        const TextureReference& shared = GetTemplate()->GetModel(i);
        if (m_models[i].Get() != shared.Get() && m_models[i].IsValid())
        {
            m_actor->ReleaseResource(m_models[i]);
            m_models[i].Clear();
        }
    }
    m_models.clear();
}

void Mesh3DComponent::LoadModels()
{
    if (m_actor && m_actor->IsRemoving())
        return;
    m_models.Reserve(m_modelPaths.size() + GetTemplate()->m_modelPaths.size());
    for (u32 i = 0; i < m_modelPaths.size(); ++i)
    {
        if (!m_modelPaths[i].IsDefault())
            m_models.push_back(m_actor->LoadResource(7, m_modelPaths[i]));
    }
    // It isn't the count of the models
    for (u32 i = 0; i < GetTemplate()->m_animationPaths.size(); ++i)
    {
        if (GetTemplate()->GetModel(i).IsValid() && !Contains(m_models, GetTemplate()->GetModel(i).Get()))
            m_models.push_back(GetTemplate()->GetModel(i));
    }
}

void Mesh3DComponent::ReleaseSkeleton()
{
    if (m_skeleton.IsValid())
    {
        if (!m_skeletonPath.IsDefault())
            m_actor->ReleaseResource(m_skeleton);
    }
    m_skeleton.Clear();
    SetSkeleton(NULL);
}

void Mesh3DComponent::LoadSkeleton()
{
    if (!m_skeletonPath.IsDefault())
        m_skeleton = m_actor->LoadResource(8, m_skeletonPath);
    else if (GetTemplate()->m_skeleton.IsValid())
        m_skeleton = GetTemplate()->m_skeleton;
}

void Mesh3DComponent::ReleaseAnimation()
{
    if (m_animation.IsValid())
    {
        if (!m_animationPath.IsDefault())
            m_actor->ReleaseResource(m_animation);
    }
    m_animation.Clear();
    SetAnimation(NULL, 0.0f);
}

void Mesh3DComponent::LoadAnimation()
{
    if (!m_animationPath.IsDefault())
        m_animation = m_actor->LoadResource(9, m_animationPath);
    else if (GetTemplate()->m_animation.IsValid())
        m_animation = GetTemplate()->m_animation;
}

void Mesh3DComponent::ReleaseAnimations()
{
    for (u32 i = 0; i < m_animations.size(); ++i)
    {
        const TextureReference& shared = GetTemplate()->GetAnimation(i);
        if (m_animations[i].Get() != shared.Get() && m_animations[i].IsValid())
        {
            m_actor->ReleaseResource(m_animations[i]);
            m_animations[i].Clear();
        }
    }
    m_animations.clear();
}

void Mesh3DComponent::LoadAnimations()
{
    m_animations.Reserve(m_animationPaths.size() + GetTemplate()->m_animationPaths.size());
    for (u32 i = 0; i < m_animationPaths.size(); ++i)
    {
        if (!m_animationPaths[i].IsDefault())
            m_animations.Add(m_actor->LoadResource(9, m_animationPaths[i]));
    }
    for (u32 i = 0; i < GetTemplate()->m_animationPaths.size(); ++i)
    {
        const TextureReference& animation = GetTemplate()->GetAnimation(i);
        if (GetTemplate()->GetAnimation(i).IsValid() && !m_animations.Contains(TextureReference(animation)))
            m_animations.Add(TextureReference(animation));
    }
}

void Mesh3DComponent::DrawMesh(void* views, const TextureReference& model, SkinnedMesh& mesh)
{
    if (m_alpha < 1.0f / 255.0f)
        return;
    Texture* resource = model.Get();
    if (resource && resource->GetModelData() && mesh.m_mesh.IsReady())
    {
        PrimitiveParameters parameters = m_parameters;
        parameters.m_color.m_a = m_alpha;
        mesh.m_mesh.SetTransform(m_transform);
        parameters.m_area = GetBounds();
        mesh.SetParameters(parameters);
        mesh.m_mesh.SetParameters(parameters);
        static_cast<ModelData*>(resource->GetModelData())->UpdateMesh(mesh.m_mesh, 0.0f, m_hasMatrices ? &m_matrices : NULL);
        mesh.m_matrices.clear();
        GetGfx()->m_worlds.AddMesh(views, &mesh, m_actor->GetDepth(), m_actor->GetHandle(), m_actor->GetScene()->GetRenderWorld());
    }
}

void Mesh3DComponent::Draw(void* views)
{
    DrawMesh(views, m_model, m_mesh);
    u32 count = GetSmaller(m_models.size(), m_meshes.size());
    for (u32 i = 0; i < count; ++i)
    {
        if (i >= m_tracks.size() || m_tracks[i] == -1 || m_player.IsVisible(m_tracks[i]))
            DrawMesh(views, m_models[i], m_meshes[i]);
    }
}

void Mesh3DComponent::SetRotation(f32 x, f32 y)
{
    Matrix44 rotationX;
    rotationX.SetRotationX(x);
    Matrix44 rotationY;
    rotationY.SetRotationY(y);
    m_rotation.SetIdentity();
    MultiplyTransforms(m_rotation, m_rotation, rotationX);
    MultiplyTransforms(m_rotation, m_rotation, rotationY);
    m_angleX = x;
    m_angleY = y;
}

void Mesh3DComponent::GetTransform(Matrix44& result) const
{
    Vec3 scale;
    scale.GetX() = GetActor()->GetScale().GetX();
    scale.GetY() = GetActor()->GetScale().GetY();
    scale.GetZ() = m_depthScale ? m_depthScale : scale.GetX();
    result.SetRotationZ(GetActor()->GetAngle());
    MultiplyTransforms(result, result, GetRotation());
    result.Scale(scale);
    result.SetPosition(GetActor()->GetPosition());
}

void Mesh3DComponent::GetInitialTransform(Matrix44& result) const
{
    Vec3 scale;
    scale.GetX() = GetActor()->GetInitialSceneScale().GetX();
    scale.GetY() = GetActor()->GetInitialSceneScale().GetY();
    scale.GetZ() = m_depthScale ? m_depthScale : scale.GetX();
    result.SetRotationZ(GetActor()->Pickable::GetInitialSceneAngle());
    result.Scale(scale);
    result.SetPosition(GetActor()->Pickable::GetInitialScenePosition());
}

void Mesh3DComponent::CollectChain(s32 node, u32 count)
{
    m_chain.clear();
    m_chainAngles.clear();
    m_chain.Reserve(count);
    m_chainAngles.Reserve(count);
    for (u32 i = 0; i < count && node != -1; ++i)
    {
        Matrix44 matrix;
        GetFullNodeMatrix(node, matrix);
        if (m_chain.size())
            m_chain.insert(m_chain.begin(), matrix);
        else
            m_chain.push_back(matrix);
        m_chainAngles.push_back(0.0f);
        node = m_player.GetSkeleton()->GetNode(node).m_parent;
    }
}

void Mesh3DComponent::ApplyChain(s32 first)
{
    s32 node = first;
    for (s32 i = m_chain.size() - 1; i >= 0 && node >= 0; --i)
    {
        s32 parent = m_player.GetSkeleton()->GetNode(node).m_parent;
        Matrix44 inverse = Matrix44::MakeIdentity();
        if (i > 0)
        {
            inverse = m_chain[i - 1];
            InvertTransform(inverse, inverse);
            Matrix44 local;
            MultiplyTransforms(local, m_chain[i], inverse);
            m_matrices[node] = local;
        }
        else if (parent != -1)
        {
            GetFullNodeMatrix(parent, inverse);
            InvertTransform(inverse, inverse);
            Matrix44 local;
            MultiplyTransforms(local, m_chain[i], inverse);
            m_matrices[node] = local;
        }
        node = parent;
    }
}

// Turns a node of the chain around itself, with all that are below it
inline void TurnChain(Vector<Matrix44>& chain, u32 first, const Matrix44& rotation)
{
    u32 count = chain.size();
    Vec4 position = chain[first].m_rows[3];
    chain[first].m_rows[3] = MakeVec4(0.0f, 0.0f, 0.0f, 0.0f);
    MultiplyTransforms(chain[first], chain[first], rotation);
    chain[first].m_rows[3] = position;
    for (u32 i = first + 1; i < count; ++i)
    {
        chain[i].m_rows[3] = chain[i].m_rows[3] - chain[first].m_rows[3];
        MultiplyTransforms(chain[i], chain[i], rotation);
        chain[i].m_rows[3] = chain[i].m_rows[3] + chain[first].m_rows[3];
    }
}

void Mesh3DComponent::ReachFromFirst(const Matrix44& target, f32 maxAngle, s32 steps, f32 tolerance)
{
    u32 count = m_chain.size();
    if (count < 2)
        return;
    u32 last = count - 1;
    f32 maxDistance = tolerance * tolerance;
    Vec3 goal = GetXyz(target.m_rows[3]);
    while (steps > 0)
    {
        for (u32 i = 0; i < count; ++i)
        {
            Vec3 toEnd = GetXyz(m_chain[last].m_rows[3] - m_chain[i].m_rows[3]);
            Vec3 toGoal = goal - GetXyz(m_chain[i].m_rows[3]);
            NormalizeFast(toEnd);
            NormalizeFast(toGoal);
            Vec3 axis;
            axis.SetCross(toEnd, toGoal);
            f32 angle = GetAngleBetween(toEnd, toGoal);
            if (angle + m_chainAngles[i] > maxAngle)
                angle = maxAngle - m_chainAngles[i];
            if (angle > c_epsilon)
            {
                NormalizeFast(axis);
                Quaternion quaternion(axis, angle);
                Matrix44 rotation;
                engine::SetRotation(rotation, quaternion);
                TurnChain(m_chain, i, rotation);
                m_chainAngles[i] += angle;
            }
            if ((goal - GetXyz(m_chain[last].m_rows[3])).GetSquaredLength() < maxDistance)
            {
                steps = 0;
                break;
            }
        }
        --steps;
    }
}

void Mesh3DComponent::ReachFromLast(const Matrix44& target, f32 maxAngle, s32 steps, f32 tolerance)
{
    u32 count = m_chain.size();
    if (count < 2)
        return;
    f32 maxDistance = tolerance * tolerance;
    Vec4 position;
    Vec3 goal = GetXyz(target.m_rows[3]);
    while (steps > 0)
    {
        for (s32 i = count - 2; i >= 0; --i)
        {
            Vec3 toEnd = GetXyz(m_chain[count - 1].m_rows[3] - m_chain[i].m_rows[3]);
            Vec3 toGoal = goal - GetXyz(m_chain[i].m_rows[3]);
            NormalizeFast(toEnd);
            NormalizeFast(toGoal);
            Vec3 axis;
            axis.SetCross(toEnd, toGoal);
            f32 angle = GetAngleBetween(toEnd, toGoal);
            if (angle + m_chainAngles[i] > maxAngle)
                angle = maxAngle - m_chainAngles[i];
            if (angle > c_epsilon)
            {
                NormalizeFast(axis);
                Quaternion quaternion(axis, angle);
                Matrix44 rotation;
                engine::SetRotation(rotation, quaternion);
                for (s32 j = count - 1; j > i; --j)
                {
                    Matrix44 inverse = m_chain[j - 1];
                    InvertTransform(inverse, inverse);
                    MultiplyTransforms(m_chain[j], m_chain[j], inverse);
                }
                position = m_chain[i].m_rows[3];
                m_chain[i].m_rows[3] = MakeVec4(0.0f, 0.0f, 0.0f, 0.0f);
                MultiplyTransforms(m_chain[i], m_chain[i], rotation);
                m_chain[i].m_rows[3] = position;
                for (u32 j = i + 1; j < count; ++j)
                    MultiplyTransforms(m_chain[j], m_chain[j], m_chain[j - 1]);
                m_chainAngles[i] += angle;
            }
            if ((goal - GetXyz(m_chain[count - 1].m_rows[3])).GetSquaredLength() < maxDistance)
            {
                steps = 0;
                break;
            }
        }
        --steps;
    }
}

void Mesh3DComponent::ReachFromLastByAngle(const Matrix44& target, f32 maxAngle, s32 steps, f32 tolerance)
{
    u32 count = m_chain.size();
    if (count < 2)
        return;
    Vec4 position;
    Vec3 goal = GetXyz(target.m_rows[3]);
    while (steps > 0)
    {
        for (s32 i = count - 2; i >= 0; --i)
        {
            Vec3 toEnd = GetXyz(m_chain[count - 1].m_rows[3] - m_chain[count - 2].m_rows[3]);
            Vec3 toGoal = goal - GetXyz(m_chain[count - 2].m_rows[3]);
            NormalizeFast(toEnd);
            NormalizeFast(toGoal);
            Vec3 axis;
            axis.SetCross(toEnd, toGoal);
            f32 angle = GetAngleBetween(toEnd, toGoal);
            if (angle + m_chainAngles[i] > maxAngle)
                angle = maxAngle - m_chainAngles[i];
            if (angle > c_epsilon)
            {
                NormalizeFast(axis);
                Quaternion quaternion(axis, angle);
                Matrix44 rotation;
                engine::SetRotation(rotation, quaternion);
                for (s32 j = count - 1; j > i; --j)
                {
                    Matrix44 inverse = m_chain[j - 1];
                    InvertTransform(inverse, inverse);
                    MultiplyTransforms(m_chain[j], m_chain[j], inverse);
                }
                position = m_chain[i].m_rows[3];
                m_chain[i].m_rows[3] = MakeVec4(0.0f, 0.0f, 0.0f, 0.0f);
                MultiplyTransforms(m_chain[i], m_chain[i], rotation);
                m_chain[i].m_rows[3] = position;
                for (u32 j = i + 1; j < count; ++j)
                    MultiplyTransforms(m_chain[j], m_chain[j], m_chain[j - 1]);
                m_chainAngles[i] += angle;
            }
            if (angle < tolerance)
            {
                steps = 0;
                break;
            }
        }
        --steps;
    }
}

void Mesh3DComponent::ReachEvenly(const Matrix44& target, f32 maxAngle)
{
    u32 count = m_chain.size();
    if (count < 2)
        return;
    Vec3 goal = GetXyz(target.m_rows[3]);
    Vec3 toEnd = GetXyz(m_chain[count - 1].m_rows[3] - m_chain[0].m_rows[3]);
    Vec3 toGoal = goal - GetXyz(m_chain[0].m_rows[3]);
    toEnd = DivideByLength(toEnd);
    toGoal = DivideByLength(toGoal);
    f32 angle = Min(1.8f * GetAngleBetween(toEnd, toGoal) / count, maxAngle);
    toGoal = goal - GetXyz(m_chain[0].m_rows[3]);
    toEnd = GetXyz(m_chain[count - 1].m_rows[3] - m_chain[0].m_rows[3]);
    Vec3 axis;
    axis.SetCross(toEnd, toGoal);
    axis = GetNormalizedFast(axis);
    Quaternion quaternion(axis, angle);
    Matrix44 rotation;
    engine::SetRotation(rotation, quaternion);
    for (u32 i = 0; i < count - 1; ++i)
        TurnChain(m_chain, i, rotation);
}

void Mesh3DComponent::UpdateReaches()
{
    if (!m_canReach)
        return;
    m_player.ToModel(m_matrices);
    for (u32 i = 0; i < m_reaches.size(); ++i)
    {
        const Reach& reach = m_reaches[i];
        CollectChain(reach.m_node, reach.m_nodeCount);
        switch (reach.m_type)
        {
        case Reach::Type_FromFirst:
            ReachFromFirst(reach.m_target, reach.m_maxAngle, reach.m_steps, reach.m_tolerance);
            break;
        case Reach::Type_FromLast:
            ReachFromLast(reach.m_target, reach.m_maxAngle, reach.m_steps, reach.m_tolerance);
            break;
        case Reach::Type_Even:
            ReachEvenly(reach.m_target, reach.m_maxAngle);
            break;
        case Reach::Type_FromLastByAngle:
            ReachFromLastByAngle(reach.m_target, reach.m_maxAngle, reach.m_steps, reach.m_tolerance);
            break;
        }
        ApplyChain(reach.m_node);
    }
    m_player.ToParent(m_matrices);
    m_reaches.clear();
}

void Mesh3DComponent::Update(f32 time)
{
    GraphicComponent::Update(time);
    m_frameTime = time;
    m_hasMatrices = 0;
    if (m_player.GetSkeleton())
    {
        if (m_matrices.size() != m_player.GetSkeleton()->GetNodeCount())
            m_matrices.resize(m_player.GetSkeleton()->GetNodeCount());
        if (m_player.IsActive())
        {
            m_hasMatrices = m_player.Update(time, m_matrices);
            UpdateReaches();
            m_player.UpdateAttachments(m_matrices);
        }
        if (!m_hasMatrices)
        {
            m_player.GetSkeleton()->GetMatrices(m_matrices);
            m_hasMatrices = 1;
        }
        else
            m_player.SendEvents(m_actor);
    }
    if (m_hasMatrices && m_player.m_mode != Animation3DPlayer::Mode_Contracted)
    {
        Matrix44 transform;
        switch (m_player.m_mode)
        {
        case Animation3DPlayer::Mode_Cine:
        {
            GetTransform(m_transform);
            transform = m_transform;
            Multiply(m_transform, m_matrices[0], transform);
            break;
        }
        case Animation3DPlayer::Mode_Expanded:
        case Animation3DPlayer::Mode_ExpandedAffectPos:
        {
            if (m_player.m_isMoved)
            {
                transform = m_moved;
                Multiply(m_moved, m_player.m_move, transform);
                m_player.m_isMoved = 0;
            }
            if (m_player.m_mode == Animation3DPlayer::Mode_ExpandedAffectPos)
            {
                m_actor->Pickable::MoveTo(m_actor->GetPosition() + GetXyz(m_moved.m_rows[3]));
                m_moved.SetPosition(0.0f, 0.0f, 0.0f);
            }
            GetTransform(m_transform);
            Multiply(transform, m_player.m_offset, m_transform);
            Multiply(m_transform, m_moved, transform);
            break;
        }
        }
    }
    else
        GetTransform(m_transform);
    UpdateBounds();
}

void Mesh3DComponent::AddModelBounds(const Texture* model, SkinnedMesh& mesh)
{
    if (!model || !model->GetModelData())
        return;
    Box bounds(Vec3::c_zero, Vec3::c_zero);
    static_cast<ModelData*>(model->GetModelData())->GetBounds(bounds, m_transform);
    m_actor->AddToBounds(bounds);
    const Aabb& minBounds = GetTemplate()->m_minBounds;
    if (!minBounds.IsZero())
        m_actor->AddToBounds(minBounds);
    mesh.m_min = static_cast<ModelData*>(model->GetModelData())->GetMin() + m_actor->GetPosition();
    mesh.m_max = static_cast<ModelData*>(model->GetModelData())->GetMax() + m_actor->GetPosition();
    if (m_hasMatrices && m_matrices.size())
    {
        mesh.m_min += GetXyz(m_matrices[0].m_rows[3]);
        mesh.m_max += GetXyz(m_matrices[0].m_rows[3]);
    }
}

void Mesh3DComponent::UpdateBounds()
{
    AddModelBounds(m_model.Get(), m_mesh);
    for (u32 i = 0; i < m_models.size(); ++i)
        AddModelBounds(m_models[i].Get(), m_mesh);
}

void Mesh3DComponent::SetSkeleton(const Texture* x) { m_player.SetSkeleton(x ? static_cast<Skeleton3D*>(x->GetModelData()) : NULL); }

void Mesh3DComponent::SetAnimation(const Texture* x, f32 time)
{
    if (!x || !x->GetModelData())
    {
        m_player.SetAnimation(NULL, NULL, 0.0f);
        m_tracks.clear();
        return;
    }
    Vec3 position = m_actor->Pickable::GetInitialScenePosition();
    m_player.SetAnimation(static_cast<Animation3D*>(x->GetModelData()), &position, time);
    if (m_tracks.size() != m_models.size())
        m_tracks.resize(m_models.size());
    for (u32 i = 0; i < m_models.size(); ++i)
    {
        const Texture* model = m_models[i].Get();
        if (model)
        {
            String8 text = model->GetPath().GetNameWithoutExtension();
            StringId name(text);
            m_tracks[i] = -1;
            s32 track;
            if (static_cast<Animation3D*>(x->GetModelData())->FindTrack(name, track))
                m_tracks[i] = track;
        }
    }
}

void Mesh3DComponent::SetNode(const StringId& name)
{
    m_player.SetNode(StringId(name));
}

bbool Mesh3DComponent::GetLocalNodeMatrix(s32 node, Matrix44& result) const
{
    if (!HasMatrices() || !HasNode(node))
        return 0;
    result = m_matrices[node];
    return 1;
}

bbool Mesh3DComponent::GetNodeMatrix(s32 node, Matrix44& result) const
{
    Matrix44 local;
    if (!GetLocalNodeMatrix(node, local))
        return 0;
    if (node == 0)
    {
        Matrix44 transform;
        GetInitialTransform(transform);
        MultiplyTransforms(result, local, transform);
    }
    else
        MultiplyTransforms(result, local, m_transform);
    return 1;
}

bbool Mesh3DComponent::GetFullNodeMatrix(s32 node, Matrix44& result) const
{
    Matrix44 local;
    if (!GetLocalNodeMatrix(node, local))
        return 0;
    if (node == 0)
    {
        Matrix44 transform;
        GetInitialTransform(transform);
        MultiplyTransforms(result, local, transform);
    }
    else
    {
        s32 parent = GetSkeleton()->GetNode(node).m_parent;
        Matrix44 parentMatrix;
        if (parent != -1)
        {
            GetFullNodeMatrix(parent, parentMatrix);
            MultiplyTransforms(result, local, parentMatrix);
        }
        else
        {
            GetTransform(parentMatrix);
            MultiplyTransforms(result, local, parentMatrix);
        }
    }
    return 1;
}

bbool Mesh3DComponent::IsNodeFinished() { return m_tree && m_tree->IsNodeFinished(); }
bbool Mesh3DComponent::Unk14() { return m_tree && m_tree->Unk68(); }
u32 Mesh3DComponent::GetNodeCount() { return m_tree ? m_tree->GetNodeCount() : 0; }

void Mesh3DComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Mesh3DComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GraphicComponent_Template::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeMember(serializer, m_minBounds, flags);
    SerializeVector(serializer, m_materials, flags);
    serializer.SerializePath(NULL, m_modelPath);
    SerializePaths(serializer, m_modelPaths);
    serializer.SerializePath(NULL, m_skeletonPath);
    serializer.SerializePath(NULL, m_animationPath);
    serializer.SerializeColor(NULL, m_color);
    SerializePaths(serializer, m_animationPaths);
    SerializeMember(serializer, m_tree, flags);
    SerializeMember(serializer, m_set, flags);
    SerializeVector(serializer, m_inputs, flags);
}

Mesh3DComponent_Template::Mesh3DComponent_Template() : m_archive(0), m_color(Color::White()) {}

bbool Mesh3DComponent_Template::Load(bbool unk)
{
    bbool result = GraphicComponent_Template::Load(unk);
    for (u32 i = 0; i < m_materials.size(); ++i)
        m_materials[i].Load(m_actorTemplate->GetUnk2C());
    if (!m_modelPath.IsDefault())
        m_model = m_actorTemplate->LoadTexture(7, m_modelPath);
    m_models.resize(m_modelPaths.size());
    for (u32 i = 0; i < m_modelPaths.size(); ++i)
    {
        if (!m_modelPaths[i].IsDefault())
            m_models[i] = m_actorTemplate->LoadTexture(7, m_modelPaths[i]);
    }
    if (!m_skeletonPath.IsDefault())
        m_skeleton = m_actorTemplate->LoadTexture(8, m_skeletonPath);
    if (!m_animationPath.IsDefault())
        m_animation = m_actorTemplate->LoadTexture(9, m_animationPath);
    m_animations.resize(m_animationPaths.size());
    for (u32 i = 0; i < m_animationPaths.size(); ++i)
    {
        if (!m_animationPaths[i].IsDefault())
            m_animations[i] = m_actorTemplate->LoadTexture(9, m_animationPaths[i]);
    }
    result &= m_tree.Load(m_actorTemplate->GetPath());
    m_set.Load(m_actorTemplate->GetUnk2C());
    Animation3DTree tree;
    tree.Build(&m_tree);
    {
        BlockSerializer serializer;
        serializer.m_factory = &g_engine.m_unk80->m_tree3DFactory;
        serializer.Init(&m_archive, 0, NULL);
        tree.Serialize(serializer, 0x80);
        serializer.Finish();
    }
    return result;
}

void Mesh3DComponent_Template::Unload(bbool unk)
{
    GraphicComponent_Template::Unload(unk);
    m_tree.Unload();
    for (u32 i = 0; i < m_materials.size(); ++i)
        m_materials[i].Unload(m_actorTemplate->GetUnk2C());
    if (m_model.IsValid())
    {
        m_actorTemplate->UnloadTexture(m_model);
        m_model.Clear();
    }
    if (m_skeleton.IsValid())
    {
        m_actorTemplate->UnloadTexture(m_skeleton);
        m_skeleton.Clear();
    }
    if (m_animation.IsValid())
    {
        m_actorTemplate->UnloadTexture(m_animation);
        m_animation.Clear();
    }
    for (u32 i = 0; i < m_animations.size(); ++i)
    {
        if (m_animations[i].IsValid())
        {
            m_actorTemplate->UnloadTexture(m_animations[i]);
            m_animations[i].Clear();
        }
    }
    m_archive.Clear();
}

Animation3DTree* Mesh3DComponent_Template::CreateTree() const
{
    Archive archive(m_archive.GetData(), m_archive.GetSize());
    BlockSerializer serializer;
    serializer.m_factory = &g_engine.m_unk80->m_tree3DFactory;
    serializer.Init(&archive, 0, NULL);
    Animation3DTree* tree = serializer.m_memory.New<Animation3DTree>();
    tree->Serialize(serializer, 0x40);
    return tree;
}

}  // namespace engine
