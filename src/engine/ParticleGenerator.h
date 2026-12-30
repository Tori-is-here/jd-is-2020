#ifndef ENGINE_PARTICLE_GENERATOR_H
#define ENGINE_PARTICLE_GENERATOR_H

#include "Aabb.h"
#include "Color.h"
#include "Material.h"
#include "Mesh.h"
#include "ObjectFactory.h"
#include "Path.h"
#include "Spline.h"
#include "StringId.h"
#include "Template.h"
#include "TextureReference.h"
#include "Vec.h"

namespace engine {

class ActorComponent;
class Serializer;
class View;

// How a value of the particles changes
class ParCurve : public FactoryObject {
public:
    static const u32 c_id = 0xF241D702;

    virtual bbool IsClass(u32 id) const { return id == c_id; }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;

private:
    Spline m_spline;
    f32 m_unk20;
    f32 m_unk24;
    f32 m_unk28;
    f32 m_unk2C;
    f32 m_unk30;
    f32 m_unk34;
    f32 m_unk38;
    f32 m_unk3C;
};

// One that follows the life of each particle
class ParLifeTimeCurve : public ParCurve {
public:
    static const u32 c_id = 0x001E7845;

    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == ParCurve::c_id;
    }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
};

class ParUnk746D3E66Curve : public ParCurve {
public:
    static const u32 c_id = 0x746D3E66;

    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == ParCurve::c_id;
    }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
};

// A part of the life of a particle
struct ParticlePhase {
    f32 m_unk0;
    Color m_unk4;
    Color m_unk14;
    f32 m_unk24;
    Vec2 m_unk28;
    Vec2 m_unk30;
    u32 m_unk38;
    u32 m_unk3C;
    u32 m_unk40;
    u32 m_unk44;
    u32 m_unk48;
    u32 m_unk4C;
};

// What the particles of an effect look like and how they move
struct ParticleParameters {
    static const u32 c_infinite = -1;

    ParticleParameters();

    Aabb m_unk0;
    Aabb m_unk10;
    Color m_unk20;
    u32 m_unk30;
    u32 m_count;  // of the particles that are made, or c_infinite
    Vec3 m_unk38;
    Vec3 m_unk44;
    Vec2 m_unk50;
    f32 m_speed;
    f32 m_unk5C;
    f32 m_unk60;
    Vec3 m_unk64;
    Vec3 m_unk70;
    Vec3 m_unk7C;
    f32 m_unk88;
    f32 m_unk8C;
    f32 m_unk90;
    u32 m_unk94;
    f32 m_unk98;
    f32 m_unk9C;
    u32 m_unkA0;
    u32 m_unkA4;
    u32 m_unkA8;
    u32 m_unkAC;
    Angle m_unkB0;
    Angle m_unkB4;
    Angle m_unkB8;
    Angle m_unkBC;
    f32 m_unkC0;
    u32 m_unkC4;
    f32 m_unkC8;
    f32 m_unkCC;
    f32 m_unkD0;
    Material m_material;
    u32 m_unk1C4;
    u32 m_unk1C8;
    u32 m_unk1CC;
    Vector<ParticlePhase> m_phases;
    ParLifeTimeCurve m_unk1DC;
    ParLifeTimeCurve m_unk21C;
    ParLifeTimeCurve m_unk25C;
    ParLifeTimeCurve m_unk29C;
    ParLifeTimeCurve m_unk2DC;
    ParLifeTimeCurve m_unk31C;
    ParLifeTimeCurve m_unk35C;
    ParLifeTimeCurve m_unk39C;
    ParLifeTimeCurve m_unk3DC;
    ParLifeTimeCurve m_unk41C;
    ParLifeTimeCurve m_unk45C;
    ParLifeTimeCurve m_unk49C;
    ParLifeTimeCurve m_unk4DC;
    ParLifeTimeCurve m_unk51C;
    ParUnk746D3E66Curve m_unk55C;
    ParUnk746D3E66Curve m_unk59C;
    ParUnk746D3E66Curve m_unk5DC;
    ParUnk746D3E66Curve m_unk61C;
    ParUnk746D3E66Curve m_unk65C;
    ParUnk746D3E66Curve m_unk69C;
    ParUnk746D3E66Curve m_unk6DC;
    ParUnk746D3E66Curve m_unk71C;
    ParUnk746D3E66Curve m_unk75C;
    ParUnk746D3E66Curve m_unk79C;
    ParUnk746D3E66Curve m_unk7DC;
    ParUnk746D3E66Curve m_unk81C;
    f32 m_unk85C;
    f32 m_unk860;
    Vec3 m_unk864;
    Vec3 m_unk870;
    Aabb m_unk87C;
    f32 m_unk88C;
    u32 m_unk890;
    f32 m_unk894;
    f32 m_unk898;
    f32 m_unk89C;
    u32 m_unk8A0;
    u32 m_unk8A4;
    u32 m_unk8A8;
    f32 m_unk8AC;
    u32 m_unk8B0;
    u32 m_unk8B4;
    u32 m_unk8B8;
    u32 m_unk8BC;
    u32 m_unk8C0;
    u32 m_unk8C4;
    u32 m_unk8C8;
    Angle m_unk8CC;
    Angle m_unk8D0;
    u32 m_unk8D4;
    u32 m_unk8D8;
    u32 m_unk8DC;
    u32 m_unk8E0;
    u32 m_unk8E4;
    u32 m_unk8E8;
    u32 m_unk8EC;
    u32 m_unk8F0;
    u32 m_unk8F4;
    u32 m_unk8F8;
    u32 m_unk8FC;
    u32 m_unk900;
    u32 m_unk904;
    u32 m_unk908;
    u32 m_unk90C;
    Vec2 m_unk910;
    f32 m_unk918;
    f32 m_unk91C;
    u32 m_unk920;
    Angle m_unk924;
    u32 m_unk928;
    u32 m_unk92C;
    u32 m_unk930;
    u32 m_unk934;
};

class ParticleGenerator_Template : public SharedTemplate {
public:
    static const u32 c_id = 0x3F672664;

    ParticleGenerator_Template();
    virtual ~ParticleGenerator_Template();

    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return SharedTemplate::IsClassId(id);
    }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    void LoadTexture(void* unk);
    const ParticleParameters& GetParameters() const { return m_parameters; }

private:
    u32 m_unk30;
    u32 m_unk34;
    u32 m_unk38;
    u32 m_unk3C;
    u32 m_unk40;
    u32 m_unk44;
    f32 m_unk48;
    ParticleParameters m_parameters;
    u32 m_unk984;
    Path m_path;
    TextureReference m_texture;
    StringId m_unk9A4;
};

// Makes particles and moves them
class ParticleGenerator {
public:
    enum Mode {
        Mode_Never,
        Mode_Always,
        Mode_AtStart
    };

    // Where the particles are made
    class Area {
    public:
        void SetDirection(const Vec3& x);
        // The result of the direction as the x axis
        Vec3 Rotate(const Vec3& x) const
        {
            return Vec3(m_cos * x.m_x - m_sin * x.m_y, m_cos * x.m_y + m_sin * x.m_x, m_depth);
        }
        const Aabb& GetBounds() const { return m_bounds; }
        const Vec3& GetPosition() const { return m_position; }
        const Vec2& GetPosition2() const { return reinterpret_cast<const Vec2&>(m_position); }
        void SetPosition(const Vec3& x) { m_position = x; }

        Aabb m_bounds;
        u8 m_unk10[0x24];
        u32 m_count;
        Vec3 m_position;
        f32 m_cos;
        f32 m_sin;
        f32 m_depth;
        u8 m_unk50[8];
    };

    // Takes one that isn't used, whose index is given. It is NULL if there are
    // too many
    static ParticleGenerator* Create(s32& index);
    static void Release(ParticleGenerator* x, s32 index);

    ~ParticleGenerator();

    void SetTemplate(const ParticleGenerator_Template* x);
    void SetMaterial(const Material& x);
    void Stop();
    void StopNow();
    void Update(f32 time, bbool isStopping);
    void Draw(ActorComponent* component, void* views);
    void SetFlipped(bbool x);
    // 1 if it is negative
    void SetStartTime(f32 x) { m_startTime = x >= 0.0f ? x : 1.0f; }
    void SetAngle(Angle x) { m_angle = x; }
    void SetScale(const Vec2& x)
    {
        m_scale = x;
        m_scale = MultiplyEach(m_scale, m_unkC2C);
    }
    // Whether something with the mode is set in this frame
    bbool IsSet(Mode mode) const { return mode == Mode_AtStart ? m_hasStarted == 0 : mode != Mode_Never; }

    bbool HasStarted() const { return m_hasStarted != 0; }
    bbool IsActive() const
    {
        if (m_isRunning)
            return m_hasStarted || m_madeCount < m_area.m_count;
        return m_hasStarted != 0;
    }
    bbool IsInfinite() const { return m_template->GetParameters().m_count == ParticleParameters::c_infinite; }

    bbool m_hasStarted;
    u8 m_unk4[8];
    bbool m_isRunning;
    u32 m_unk10;
    u32 m_madeCount;
    u32 m_unk18;
    u32 m_unk1C;
    u8 m_unk20[4];
    const ParticleGenerator_Template* m_template;
    u8 m_unk28[0x18C];
    Area m_area;
    f32 m_speed;
    u8 m_unk210[0x2C];
    f32 m_unk23C;
    u8 m_unk240[0xC];
    f32 m_period;
    u8 m_unk250[0x14];
    Angle m_angle;
    u8 m_unk268[4];
    Angle m_unk26C;
    Angle m_unk270;
    u8 m_unk274[0x10];
    f32 m_startTime;
    Material m_material;
    u8 m_unk378[4];
    s32 m_unk37C;
    u8 m_unk380[0x708];
    bbool m_isFlipped;
    u8 m_unkA8C[0x28];
    s32 m_unkAB4;
    Mode m_angleMode;
    u8 m_unkABC[0x38];
    bbool m_isInWorld;
    u8 m_unkAF8[4];
    f32 m_time;
    u8 m_unkB00[0xC0];
    Color m_color;
    PrimitiveParameters m_primitive;
    s32 m_unkBF4;
    f32 m_alpha;
    u8 m_unkBFC[0x24];
    f32 m_startAngle;
    Vec2 m_scale;
    Vec2 m_unkC2C;
    u8 m_unkC34[0x64];
};

}  // namespace engine

#endif  // ENGINE_PARTICLE_GENERATOR_H
