#ifndef ENGINE_CAMERA_MODIFIER_H
#define ENGINE_CAMERA_MODIFIER_H

#include "FloatMath.h"
#include "Serializer.h"
#include "Vec.h"
#include "Vector.h"

#include <float.h>

namespace engine {

// The names of these classes are guesses

// What the modifiers of a kind have in common
class CameraModifier_Template {
public:
    static const char* GetTypeName();

    CameraModifier_Template()
        : m_unk0(FLT_MAX),
          m_unk4(FLT_MAX),
          m_unk8(0),
          m_unkC(1),
          m_unk10(0),
          m_isVertical(0),
          m_isFree(0),
          m_unk20(8.0f),
          m_unk24(22.0f),
          m_unk28(Vec2(0.1f, 0.1f)),
          m_unk30(Vec2(2.0f, 2.0f)),
          m_unk38(0.01f),
          m_unk3C(Vec2(0.1f, 0.1f)),
          m_unk44(Vec2(0.1f, 0.1f)),
          m_unk4C(Vec2::c_zero),
          m_unk54(Vec2::c_zero),
          m_unk5C(Vec2::c_zero),
          m_unk64(Vec2::c_zero),
          m_unk6C(Vec2::c_zero),
          m_unk74(Vec2::c_zero),
          m_unk7C(Vec2::c_zero),
          m_unk84(Vec2::c_zero),
          m_unk8C(Vec2::c_zero),
          m_unk94(0.0f),
          m_unk98(0.0f),
          m_unk9C(Vec2::c_zero),
          m_unkA4(Vec2::c_zero),
          m_unkAC(Vec2::c_zero),
          m_unkB4(Vec2::c_zero),
          m_unkBC(Vec2::c_zero),
          m_unkC4(0.0f),
          m_unkC8(0.0f),
          m_offset(Vec3::c_invalid),
          m_unkD8(0.0f),
          m_unkDC(0.0f),
          m_unkE0(0.0f),
          m_unkE4(0.0f),
          m_unkE8(Vec3::c_invalid),
          m_unkF4(Vec3::c_invalid),
          m_unk100(Vec3::c_invalid),
          m_unk10C(Vec3::c_invalid),
          m_unk118(0.0f),
          m_unk11C(0.0f),
          m_unk120(Vec2::c_one),
          m_unk128(Vec2::c_one),
          m_unk130(0.5f),
          m_unk134(0.0f),
          m_unk138(FLT_MAX),
          m_unk13C(FLT_MAX),
          m_unk140(FLT_MAX),
          m_unk144(0.0f),
          m_unk148(0.0f),
          m_unk14C(0.01f),
          m_unk150(0.1f),
          m_unk154(0.0f),
          m_unk158(0.0f)
    {
    }

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    f32 m_unk0;
    f32 m_unk4;
    bbool m_unk8;
    bbool m_unkC;
    bbool m_unk10;
    bbool m_isVertical;
    bbool m_isFree;
    Angle m_fieldOfView;
    f32 m_unk20;
    f32 m_unk24;
    Vec2 m_unk28;
    Vec2 m_unk30;
    f32 m_unk38;
    Vec2 m_unk3C;
    Vec2 m_unk44;
    Vec2 m_unk4C;
    Vec2 m_unk54;
    Vec2 m_unk5C;
    Vec2 m_unk64;
    Vec2 m_unk6C;
    Vec2 m_unk74;
    Vec2 m_unk7C;
    Vec2 m_unk84;
    Vec2 m_unk8C;
    f32 m_unk94;
    f32 m_unk98;
    Vec2 m_unk9C;
    Vec2 m_unkA4;
    Vec2 m_unkAC;
    Vec2 m_unkB4;
    Vec2 m_unkBC;
    f32 m_unkC4;
    f32 m_unkC8;
    Vec3 m_offset;
    f32 m_unkD8;
    f32 m_unkDC;
    f32 m_unkE0;
    f32 m_unkE4;
    Vec3 m_unkE8;
    Vec3 m_unkF4;
    Vec3 m_unk100;
    Vec3 m_unk10C;
    f32 m_unk118;
    f32 m_unk11C;
    Vec2 m_unk120;
    Vec2 m_unk128;
    f32 m_unk130;
    f32 m_unk134;
    f32 m_unk138;
    f32 m_unk13C;
    f32 m_unk140;
    f32 m_unk144;
    f32 m_unk148;
    f32 m_unk14C;
    f32 m_unk150;
    f32 m_unk154;
    f32 m_unk158;
};

// How a camera is changed by one modifier
class CameraModifier {
public:
    // How far the camera may go past a side, and how long that takes in seconds
    struct Side {
        Side() : m_distance(0.0f), m_timeIn(1.0f), m_timeOut(2.0f), m_wait(5.0f) {}

        static const char* GetTypeName() { return NULL; }
        void Serialize(Serializer& serializer, u32 flags)
        {
            serializer.BeginClass(sizeof(*this), 4);
            if (serializer.BeginItem(NULL, 0))
            {
                SerializeMembers(serializer, flags);
                serializer.EndObject();
            }
        }
        void SerializeMembers(Serializer& serializer, u32 flags)
        {
            if (serializer.BeginCondition(flags, Serializer::Condition_Data))
            {
                serializer.SerializeF32(NULL, m_distance);
                serializer.SerializeF32(NULL, m_timeIn);
                serializer.SerializeF32(NULL, m_wait);
                serializer.SerializeF32(NULL, m_timeOut);
            }
            serializer.EndCondition();
        }
        bbool IsUsed() const { return 0.0f != m_distance; }

        f32 m_distance;
        f32 m_timeIn;
        f32 m_timeOut;
        f32 m_wait;
    };

    CameraModifier()
        : m_priority(0), m_limitsLeft(1), m_limitsRight(1), m_limitsTop(1), m_limitsBottom(1), m_unk8(0), m_unkC(Vec2::c_zero),
          m_unk14(1), m_unk18(0.0f), m_unk1C(0.1f), m_unk20(0), m_offset(Vec3(0.0f, 0.0f, 13.0f)),
          m_unk30(Vec3(0.0f, 0.0f, 22.0f)), m_startBlend(0.0f), m_endBlend(0.0f)
    {
    }

    static const char* GetTypeName();
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    bbool HasSides() const { return m_left.IsUsed() || m_right.IsUsed() || m_top.IsUsed() || m_bottom.IsUsed(); }

    s32 m_priority;
    bool m_limitsLeft;
    bool m_limitsRight;
    bool m_limitsTop;
    bool m_limitsBottom;
    bool m_unk8;
    Vec2 m_unkC;
    bool m_unk14;
    f32 m_unk18;
    f32 m_unk1C;
    u32 m_unk20;
    Vec3 m_offset;
    Vec3 m_unk30;
    Side m_left;
    Side m_right;
    Side m_top;
    Side m_bottom;
    // The sizes of the areas in which the change starts and ends little by little
    f32 m_startBlend;
    f32 m_endBlend;
};

// The values of a modifier and of its template together
class CameraModifierValues {
public:
    CameraModifierValues()
        : m_settings(NULL), m_template(NULL), m_fieldOfView(0.7853982f), m_unkC(0.0f), m_unk10(0.0f), m_unk14(0.0f),
          m_offset(Vec3::c_zero), m_unk24(Vec3::c_zero), m_direction(Vec2::c_right), m_unk38(Vec3::c_zero),
          m_unk44(Vec3::c_zero), m_unk50(0.0f), m_unk54(0.0f), m_unk58(0), m_limitsLeft(0), m_limitsRight(0), m_limitsTop(0),
          m_limitsBottom(0), m_unk6C(0), m_unk70(0.0f), m_unk74(0.0f), m_unk78(1), m_isVertical(0), m_isHorizontal(0),
          m_unk84(0.0f), m_unk88(0.0f), m_unk8C(0.0f)
    {
    }

    void Init(const CameraModifier* settings, const CameraModifier_Template* t);

    const CameraModifier* m_settings;
    const CameraModifier_Template* m_template;
    f32 m_fieldOfView;
    f32 m_unkC;
    f32 m_unk10;
    f32 m_unk14;
    Vec3 m_offset;
    Vec3 m_unk24;
    Vec2 m_direction;
    Vec3 m_unk38;
    Vec3 m_unk44;
    f32 m_unk50;
    f32 m_unk54;
    bbool m_unk58;
    bbool m_limitsLeft;
    bbool m_limitsRight;
    bbool m_limitsTop;
    bbool m_limitsBottom;
    bbool m_unk6C;
    f32 m_unk70;
    f32 m_unk74;
    bbool m_unk78;
    bbool m_isVertical;
    bbool m_isHorizontal;
    f32 m_unk84;
    f32 m_unk88;
    f32 m_unk8C;

private:
    // Copies one value that isn't left out
    typedef void (*TemplateSetter)(const CameraModifier_Template* t, CameraModifierValues* values);
    typedef void (*Setter)(const CameraModifier* settings, CameraModifierValues* values);

    static void SetFieldOfView(const CameraModifier_Template* t, CameraModifierValues* x) { x->m_fieldOfView = t->m_fieldOfView.m_radians; }
    static void SetUnk50(const CameraModifier_Template* t, CameraModifierValues* x) { x->m_unk50 = t->m_unk4; }
    static void SetUnk54(const CameraModifier_Template* t, CameraModifierValues* x) { x->m_unk54 = t->m_unk0; }
    static void SetUnk84(const CameraModifier_Template* t, CameraModifierValues* x) { x->m_unk84 = t->m_unk138; }
    static void SetUnk88(const CameraModifier_Template* t, CameraModifierValues* x) { x->m_unk88 = t->m_unk13C; }
    static void SetUnk8C(const CameraModifier_Template* t, CameraModifierValues* x) { x->m_unk8C = t->m_unk140; }

    static void SetLimitsLeft(const CameraModifier* s, CameraModifierValues* x) { x->m_limitsLeft = s->m_limitsLeft; }
    static void SetLimitsRight(const CameraModifier* s, CameraModifierValues* x) { x->m_limitsRight = s->m_limitsRight; }
    static void SetLimitsTop(const CameraModifier* s, CameraModifierValues* x) { x->m_limitsTop = s->m_limitsTop; }
    static void SetLimitsBottom(const CameraModifier* s, CameraModifierValues* x) { x->m_limitsBottom = s->m_limitsBottom; }
    static void SetUnk6C(const CameraModifier* s, CameraModifierValues* x) { x->m_unk6C = s->m_unk8; }

    void SetTemplate(const CameraModifier_Template* t);

    Vector<TemplateSetter> m_templateSetters;
    Vector<Setter> m_setters;
};

}  // namespace engine

#endif  // ENGINE_CAMERA_MODIFIER_H
