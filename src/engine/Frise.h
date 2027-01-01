#ifndef ENGINE_FRISE_H
#define ENGINE_FRISE_H

#include "Color.h"
#include "FriseParts.h"
#include "ObjectFactory.h"
#include "Pickable.h"
#include "Vec2Triple.h"

namespace engine {

class FriseConfig;
class GFXMaterialShader_Template;

// A strip of pictures along a line, such as the ground. The name of the class is
// known
class Frise : public Pickable {
public:
    static const u32 c_id = 0x99BA2AA8;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Pickable::IsClassId(id);
    }

    static const char* GetTypeName() NEVER_INLINE { return GetObjectName(); }
    static const char* GetObjectName();

    static void operator delete(void* p)
    {
        if (p)
            Free(p);
    }

    Frise();
    // The destructor is the compiler's own

    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return CreateObject<Frise>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual Type GetType() const { return Type_Frise; }
    virtual void Remove();
    virtual void Load(u32 mode);
    virtual void Start(bbool unk);
    virtual void Stop(bbool unk);
    virtual void Unload(bbool unk);
    virtual void Update(f32 time);
    virtual void Draw(void* unk);
    virtual void OnEvent(GameEvent* event);
    virtual void Unk60();
    virtual void Unk64();
    virtual void OnMoved(const Vec3& from);
    virtual void OnDepthChanged(f32 from);
    virtual void OnTurned(f32 from);
    virtual void OnScaleChanged(const Vec2& from);
    virtual void Unk84();
    virtual void LoadTemplate();
    virtual void Pause();
    virtual void Resume();

    static void Unk277F48(const Vector<Frise*>& frises);
    void Unk26F6E0();
    void Reload();
    void SetColor(const Color& color);
    void SetAlpha(f32 alpha);
    void ResetColors();
    void ResetParameters();
    void Clear();

    Color GetColor() const { return m_drawnParameters.m_color; }

private:
    enum Mode {
        Mode_Unk0,
        Mode_Unk1,
        Mode_Unk2,
        Mode_Unk3,
        Mode_Unk4,
        Mode_Unk5
    };

    void Unk26CF04();
    FriseConfig* GetConfig() const;

    // If it isn't where its shape was made
    void CheckTransform();
    void UpdateShape();
    void MoveParts();
    void UpdateFluid(const Vec2Triple& transform);
    void UpdateColor(f32 time);
    void UpdateLastCollision();
    void UpdateCollision();
    void EnableCollision();
    void DisableCollision();
    void Unk270264(const Vec2Triple& transform);
    void Unk270494(const Vec2Triple& transform);
    void Unk270670(const FriseConfig* config);
    void Unk2706F4();
    void Unk2730A4(bbool unk);
    void Unk2738D4(const Vec2Triple& transform);
    void Unk273EA4();
    void Unk290060(const Vec2Triple& transform);
    void Unk294890(const f32& unk);
    void Unk26E194();
    void DrawParts(void* views);
    void LoadShader();
    void UnloadShader();
    void Unk26FBA0(bbool unk);
    void Unk272C98();
    void Unk274808();
    void Unk284354();
    void Unk290CC0();
    void Unk293E74();
    void Unk293FD4();
    void Unk294A5C();

    f32 m_unkA0;
    PointList m_points;
    u32 m_unkBC;
    bbool m_unkC0;
    PrimitiveParameters m_parameters;
    PrimitiveParameters m_drawnParameters;
    f32 m_unk10C;
    f32 m_unk110;
    u8 m_unk114;
    u8 m_unk115;
    f32 m_unk118;
    Vec2 m_unk11C;
    Vec2 m_unk124;
    f32 m_unk12C;
    u32 m_unk130;
    u32 m_unk134;
    f32 m_unk138;
    bbool m_unk13C;
    u32 m_mode;
    bbool m_unk144;
    bbool m_unk148;
    Path m_unk14C;
    GFXMaterialShader_Template* m_shader;
    bbool m_unk168;
    Vec2Triple m_unk16C;
    f32 m_unk184;
    f32 m_unk188;
    f32 m_unk18C;
    bbool m_unk190;
    bbool m_unk194;
    bbool m_unk198;
    u32 m_unk19C_0 : 1;
    u32 m_unk19C_1 : 1;
    u32 m_unk19C_2 : 1;
    u32 m_unk1A0;
    f32 m_unk1A4;
    FriseGeometry m_geometry;
    FriseFluid* m_fluid;
    FriseMovingMesh* m_movingMesh;
    FriseStillMesh* m_stillMesh;
    FriseOverlayMesh* m_overlayMesh;
    FriseCollision* m_collision;
    PointList m_unk208;
    PolyLine m_line;
    Color m_unk284;
    Color m_unk294;
    f32 m_unk2A4;
    f32 m_unk2A8;
    u32 m_unk2AC;
    u32 m_unk2B0;
    Vector<ObjectReference> m_unk2B4;
};

}  // namespace engine

#endif  // ENGINE_FRISE_H
