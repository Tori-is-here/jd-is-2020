#ifndef ENGINE_FADE_CURVES_H
#define ENGINE_FADE_CURVES_H

#include "EngineTypes.h"
#include "Map.h"
#include "Serializer.h"
#include "Vector.h"

namespace engine {

// The names in this file are guesses

// How a volume changes over time
class FadeCurve {
public:
    virtual ~FadeCurve();
    // Both from 0 to 1
    virtual f32 GetValue(f32 x) = 0;
};

// One that starts or ends silent
class SimpleFadeCurve : public FadeCurve {
public:
    SimpleFadeCurve(f32 decibels);
    virtual f32 GetValue(f32 x);

private:
    f32 m_exponent;
};

// One with a different shape at the start, in the middle and at the end
class SplitFadeCurve : public FadeCurve {
public:
    SplitFadeCurve(f32 start, f32 middle, f32 end);
    virtual f32 GetValue(f32 x);

private:
    f32 m_exponents[3];
};

// The names of the curves are ids. The name of the class is a guess
class FadeCurveId {
public:
    FadeCurveId() : m_value(0) {}
    FadeCurveId(s32 x) : m_value(x) {}
    FadeCurveId(const FadeCurveId& x) : m_value(x.m_value) {}

    s32 GetValue() const { return m_value; }
    bbool operator<(const FadeCurveId& x) const { return m_value < x.m_value; }

private:
    s32 m_value;
};

struct FadeCurve_Template {
    enum Type {
        Type_Simple0,
        Type_Simple1,
        Type_Simple2,
        Type_Simple3,
        Type_Simple4,
        Type_Simple5,
        Type_Simple6,
        Type_Split7,
        Type_Split8,
        Type_Split9,
        Type_Split10
    };

    static const char* GetTypeName() NEVER_INLINE { return NULL; }

    FadeCurve_Template();
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    FadeCurveId m_type;
    // In decibels. Simple curves only use the second one
    f32 m_start;
    f32 m_middle;
    f32 m_end;
};

// The curves of the sound's settings
class FadeCurves : public Map<FadeCurveId, FadeCurve*> {
public:
    FadeCurves() NEVER_INLINE {}
    ~FadeCurves();

    void Clear();
    void Init(const Vector<FadeCurve_Template>& templates);
};

}  // namespace engine

#endif  // ENGINE_FADE_CURVES_H
