#ifndef ENGINE_CURVE_PARAMS_H
#define ENGINE_CURVE_PARAMS_H

#include "ObjectFactory.h"
#include "Serializer.h"
#include "SmallVector.h"

namespace engine {

// A function that is described by some numbers
class BaseCurveParams : public FactoryObject {
public:
    static const u32 c_id = 0x9E41C323;

    static bbool IsClassId(u32 id) { return id == c_id; }

    BaseCurveParams();
    virtual ~BaseCurveParams() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) BaseCurveParams; }
    // The value before it is scaled
    virtual f32 Evaluate(f32 x);
    void SerializeMembers(Serializer& serializer, u32 flags);

    f32 GetValue(f32 x);

    f32 m_inputOffset;
    f32 m_outputOffset;
    f32 m_inputScale;
    f32 m_outputScale;
    f32 m_minInput;
    f32 m_maxInput;
    f32 m_minOutput;
    f32 m_maxOutput;
    bbool m_repeats;
    bbool m_isInverted;
    SmallVector<u32, 1, 5> m_unk2C;
};

// Goes from 0 to a value, slowly at both ends
class LogisticParams : public BaseCurveParams {
public:
    static const u32 c_id = 0xF35691F8;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return BaseCurveParams::IsClassId(id);
    }

    LogisticParams();
    virtual ~LogisticParams() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) LogisticParams; }
    virtual f32 Evaluate(f32 x);
    // How long it takes there and back
    virtual f32 GetPeriod() { return 2.0f * (m_maxInput - m_minInput); }
    void SerializeMembers(Serializer& serializer, u32 flags);

    f32 GetDoubleHeight() const;

private:
    f32 m_height;
};

}  // namespace engine

#endif  // ENGINE_CURVE_PARAMS_H
