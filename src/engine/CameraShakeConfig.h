#ifndef ENGINE_CAMERA_SHAKE_CONFIG_H
#define ENGINE_CAMERA_SHAKE_CONFIG_H

#include "CurveParams.h"
#include "StringId.h"
#include "Template.h"
#include "Vector.h"

namespace engine {

// A wave that goes up and down softly
class CameraShakeCurveParams : public BaseCurveParams {
public:
    static const u32 c_id = 0xC2243BF4;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return BaseCurveParams::IsClassId(id);
    }
    static const char* GetTypeName() { return NULL; }

    CameraShakeCurveParams()
        : m_frequency(5.0f), m_height(1.0f), m_phase(0.0f), m_isValid(0), m_intensity(1.0f), m_easeIn(0.0f), m_easeOut(1.0f)
    {
    }
    virtual ~CameraShakeCurveParams() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) CameraShakeCurveParams; }
    virtual f32 Evaluate(f32 x);
    virtual f32 GetPeriod() { return m_maxInput - m_minInput; }
    void SerializeMembers(Serializer& serializer, u32 flags);

    // The times are in seconds
    void Set(f32 intensity, f32 duration, f32 easeIn, f32 easeOut)
    {
        m_minOutput = -1.0f;
        m_maxOutput = 1.0f;
        m_intensity = intensity;
        m_maxInput = duration;
        m_easeIn = easeIn;
        m_easeOut = easeOut;
        m_isValid = 1;
    }

private:
    f32 m_frequency;
    f32 m_height;
    f32 m_phase;
    bbool m_isValid;
    f32 m_intensity;
    f32 m_easeIn;
    f32 m_easeOut;
};

// How the camera shakes after something happened
class CameraShake {
public:
    static const char* GetTypeName();

    CameraShake();

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    const StringId& GetName() const { return m_name; }
    bbool IsValid() const { return m_isValid; }
    // Whether its numbers make sense
    void Check();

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

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void* Create() const { return New(); }
    static CameraShakeConfig_Template* New();
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    const Vector<CameraShake>& GetShakes() const { return m_shakes; }

private:
    Vector<CameraShake> m_shakes;
};

}  // namespace engine

#endif  // ENGINE_CAMERA_SHAKE_CONFIG_H
