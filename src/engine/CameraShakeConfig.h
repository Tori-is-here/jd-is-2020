#ifndef ENGINE_CAMERA_SHAKE_CONFIG_H
#define ENGINE_CAMERA_SHAKE_CONFIG_H

#include "ObjectFactory.h"
#include "SmallVector.h"
#include "StringId.h"
#include "Template.h"
#include "Vector.h"

namespace engine {

// A value that goes up and down at random
class BaseCurveParams : public FactoryObject {
public:
    static const u32 c_id = 0x9E41C323;

    BaseCurveParams();
    virtual ~BaseCurveParams() {}

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    f32 GetValue(f32 time);

private:
    f32 m_unk4;
    f32 m_unk8;
    f32 m_unkC;
    f32 m_unk10;
    f32 m_unk14;
    f32 m_unk18;
    f32 m_unk1C;
    f32 m_unk20;
    u32 m_unk24;
    u32 m_unk28;
    SmallVector<u32, 1, 5> m_unk2C;
};

class CameraShakeCurveParams : public BaseCurveParams {
public:
    static const u32 c_id = 0xC2243BF4;

    CameraShakeCurveParams();
    virtual ~CameraShakeCurveParams() {}

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual f32 GetLength();

private:
    f32 m_unk40;
    f32 m_unk44;
    f32 m_unk48;
    bbool m_unk4C;
    f32 m_unk50;
    f32 m_unk54;
    f32 m_unk58;
};

// How the camera shakes after something happened
class CameraShake {
public:
    CameraShake();

    const StringId& GetName() const { return m_name; }
    f32 GetDuration() const { return m_duration; }
    bbool IsValid() const { return m_isValid; }
    Vec3 GetOffset(f32 time) { return Vec3(m_x.GetValue(time), m_y.GetValue(time), m_z.GetValue(time)); }

    StringId m_name;
    f32 m_intensity;
    f32 m_duration;
    f32 m_easeIn;
    f32 m_easeOut;
    CameraShakeCurveParams m_x;
    CameraShakeCurveParams m_y;
    CameraShakeCurveParams m_z;
    bbool m_isValid;
};

// The kinds of shaking that a game has
class CameraShakeConfig_Template : public SharedTemplate {
public:
    static const u32 c_id = 0x04623994;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return SharedTemplate::IsClassId(id);
    }

    CameraShakeConfig_Template() {}
    virtual ~CameraShakeConfig_Template() {}

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    const Vector<CameraShake>& GetShakes() const { return m_shakes; }

private:
    Vector<CameraShake> m_shakes;
};

}  // namespace engine

#endif  // ENGINE_CAMERA_SHAKE_CONFIG_H
