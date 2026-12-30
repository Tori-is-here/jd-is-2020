#include "Camera3DComponent.h"

#include "Actor.h"
#include "Mesh3DComponent.h"
#include "Serializer.h"

namespace engine {

void Camera3DComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Camera3DComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponentTemplate::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeId(NULL, m_node);
}

void Camera3DComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Camera3DComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk100))
    {
        serializer.SerializeF32(NULL, m_startTime);
        serializer.SerializeF32(NULL, m_stopTime);
    }
    serializer.EndCondition();
    serializer.BeginEnum(NULL, m_cameras);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(CameraControllerManager::Camera_Main, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(CameraControllerManager::Camera_Remote, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(CameraControllerManager::Camera_Both, NULL);
    serializer.EndEnum();
    serializer.SerializeF32(NULL, m_startTime);
    serializer.SerializeF32(NULL, m_stopTime);
    serializer.SerializeF32(NULL, m_unk20);
}

void Camera3DComponent::Load(u32 mode)
{
    m_mesh = m_actor->GetComponent<Mesh3DComponent>();
    m_actor->AddListener(EventTrigger::c_id, this);
}

void Camera3DComponent::Start()
{
    if (m_cameras & CameraControllerManager::Camera_Main)
    {
        m_manager = CameraControllerManager::Get(CameraControllerManager::Camera_Main);
        if (m_manager)
            m_manager->Add(this);
    }
}

void Camera3DComponent::Stop()
{
    if (m_isActive)
        SetActive(0);
    if (m_manager)
        m_manager->Remove(this);
    if (m_remoteManager)
        m_remoteManager->Remove(this);
}

void Camera3DComponent::Unk90()
{
    if (m_mesh)
    {
        const Skeleton3D* skeleton = m_mesh->GetSkeleton();
        if (skeleton)
            m_node = skeleton->FindNode(GetTemplate()->GetNode());
    }
}

void Camera3DComponent::ReceiveEvent(GameEvent* event)
{
    if (event->IsClass(EventTrigger::c_id))
        SetActive(!m_isActive);
}

void Camera3DComponent::SetActive(bbool x)
{
    m_isActive = x;
    if (x)
    {
        if (m_manager)
            m_manager->Activate(this, m_startTime);
        if (m_remoteManager)
            m_remoteManager->Activate(this, m_startTime);
        m_lastPosition = m_position;
    }
    else
    {
        if (m_manager)
            m_manager->Deactivate(this, m_stopTime);
        if (m_remoteManager)
            m_remoteManager->Deactivate(this, m_stopTime);
    }
}

static inline Vec3 GetXyz(Vec4 x)
{
    Vec3 result;
    result.m_x = x.m_x;
    result.m_y = x.m_y;
    result.m_z = x.m_z;
    return result;
}

void Camera3DComponent::Update(f32 time)
{
    Matrix44 matrix;
    if (m_mesh->GetNodeMatrix(m_node, matrix))
    {
        m_position = GetXyz(matrix[3]);
        m_direction = GetXyz(matrix[0]);
        m_up = GetXyz(matrix[1]);
    }
    // A cut
    if ((m_position - m_lastPosition).GetSquaredLength() > 100.0f)
        CameraControllerManager::Teleport(CameraControllerManager::Camera_Both, m_position);
    m_lastPosition = m_position;
}

void Camera3DComponent::GetView(CameraView& view)
{
    f32 unk, upZ, upY, upX, directionZ, directionY, directionX, positionZ, positionY, positionX;
    positionX = m_position.m_x;
    positionY = m_position.m_y;
    positionZ = m_position.m_z;
    directionX = m_direction.m_x;
    directionY = m_direction.m_y;
    directionZ = m_direction.m_z;
    upX = m_up.m_x;
    upY = m_up.m_y;
    upZ = m_up.m_z;
    unk = m_unk20;
    view.m_position.m_x = positionX;
    view.m_position.m_y = positionY;
    view.m_position.m_z = positionZ;
    view.m_direction.m_x = directionX;
    view.m_direction.m_y = directionY;
    view.m_direction.m_z = directionZ;
    view.m_up.m_x = upX;
    view.m_up.m_y = upY;
    view.m_up.m_z = upZ;
    view.m_unk2C = unk;
}

}  // namespace engine
