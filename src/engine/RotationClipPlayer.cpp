#include "RotationClip.h"

#include "Actor.h"
#include "MaterialGraphicComponent.h"
#include "Mesh3DComponent.h"
#include "SingleInstanceMesh3DComponent.h"

namespace engine {

u32 RotationClipPlayer::GetClipId() const { return RotationClip::c_id; }

void RotationClipPlayer::Update(f64 ticks)
{
    RotationClip* clip = static_cast<RotationClip*>(m_clip);
    CurveValues<3> values;
    SetValues(values, clip->GetX(), clip->GetY(), clip->GetZ(), ticks);
    SetAngles(values);
}

void RotationClipPlayer::OnSeek()
{
    ClipPlayer::OnSeek();
    RotationClip* clip = static_cast<RotationClip*>(m_clip);
    CurveValues<3> values;
    SetValues(values, clip->GetX(), clip->GetY(), clip->GetZ(), 0.0f);
    SetAngles(values);
}

void RotationClipPlayer::SetAngles(CurveValues<3>& values)
{
    const Vector<Actor*>& actors = GetActors();
    for (Actor* const* i = actors.begin(); i != actors.end(); ++i)
    {
        Actor* actor = *i;
        Vec3 angles = Vec3::c_zero;
        MaterialGraphicComponent* graphic = actor->GetComponent<MaterialGraphicComponent>();
        if (graphic)
        {
            if (values.m_isSet[0])
                angles.m_x = values.m_values[0];
            if (values.m_isSet[1])
                angles.m_y = values.m_values[1];
            graphic->SetExtraAngles(graphic->GetAngleX() + angles.GetX(), graphic->GetAngleY() + angles.GetY());
        }
        Mesh3DComponent* mesh = actor->GetComponent<Mesh3DComponent>();
        if (mesh)
            mesh->SetRotation(values.GetValue(0), values.GetValue(1));
        SingleInstanceMesh3DComponent* instance = actor->GetComponent<SingleInstanceMesh3DComponent>();
        if (instance)
            instance->SetRotation(values.GetValue(0), values.GetValue(1));
        if (values.m_isSet[2])
            angles.m_z = values.m_values[2];
        actor->SetLocalAngle(angles.m_z + actor->GetInitialLocalAngle());
    }
}

}  // namespace engine
