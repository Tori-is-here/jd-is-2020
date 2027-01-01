#include "FriseConfig.h"
#include "GameMaterial.h"
#include "Serializer.h"

#include <float.h>

namespace engine {

void FluidPartConfig::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void FluidPartConfig::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeU32(NULL, m_unk54);
    serializer.SerializeColor(NULL, m_color);
    serializer.SerializeF32(NULL, m_unk0);
    serializer.SerializePath(NULL, m_unk14);
    serializer.SerializePath(NULL, m_unk2C);
    m_unk64[0] = StringId(m_unk14.GetId());
    m_unk64[1] = StringId(m_unk2C.GetId());
    serializer.SerializeF32(NULL, m_unk4C);
    serializer.SerializeS32(NULL, m_unk58);
    serializer.SerializeF32(NULL, m_unk60);
    serializer.SerializeS32(NULL, m_hasUnk60);
}

inline void FriseConfig::Fluid::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

inline void FriseConfig::Texture::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

inline void FriseConfig::TextureCollision::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

inline void FriseConfig::Collision::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

inline void FriseConfig::Fill::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

inline void FriseConfig::Wave::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void FriseConfig::Fluid::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeF32(NULL, m_waveDamping);
    serializer.SerializeF32(NULL, m_waveStep);
    serializer.SerializeF32(NULL, m_waveReturn);
    serializer.SerializeF32(NULL, m_restHeight);
    serializer.SerializeF32(NULL, m_waveSpread);
    serializer.SerializeF32(NULL, m_highestWave);
    serializer.SerializeF32(NULL, m_lowestWave);
    serializer.SerializeF32(NULL, m_waveStrength);
    serializer.SerializeF32(NULL, m_waveDistance);
    serializer.SerializeU32(NULL, m_wavePointsPerLine);
    serializer.SerializeF32(NULL, m_enterStrength);
    serializer.SerializeF32(NULL, m_leaveStrength);
    serializer.SerializeF32(NULL, m_waveReach);
    serializer.SerializeU32(NULL, m_unk210);
    serializer.SerializeU32(NULL, m_unk214);
    serializer.SerializeVec3(NULL, m_unk218);
    serializer.SerializeVec2(NULL, m_unk224);
    serializer.SerializeU32(NULL, m_front.m_isUsed);
    serializer.SerializeF32(NULL, m_front.m_unk4);
    serializer.SerializeF32(NULL, m_front.m_unk8);
    serializer.SerializeF32(NULL, m_front.m_unkC);
    serializer.SerializeF32(NULL, m_front.m_unk10);
    serializer.SerializeU32(NULL, m_back.m_isUsed);
    serializer.SerializeF32(NULL, m_back.m_unk4);
    serializer.SerializeF32(NULL, m_back.m_unk8);
    serializer.SerializeF32(NULL, m_back.m_unkC);
    serializer.SerializeF32(NULL, m_back.m_unk10);
    serializer.SerializeF32(NULL, m_unk254);
    serializer.SerializeF32(NULL, m_waveWidth);
    serializer.SerializeF32(NULL, m_startDamping);
    serializer.SerializeF32(NULL, m_endDamping);
    serializer.SerializeF32(NULL, m_dampedLength);
    serializer.SerializeF32(NULL, m_maxWave);
    serializer.SerializeU32(NULL, m_unk264);
    serializer.SerializeU32(NULL, m_waveCount);
    serializer.SerializeF32(NULL, m_waveBlend);
    serializer.SerializePath(NULL, m_objectPath);
    SerializeVector(serializer, m_fluidParts, flags);
}

inline void FriseConfig::TextureCollision::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeS32(NULL, m_isSolid);
    serializer.SerializeF32(NULL, m_height);
    serializer.SerializeVec2(NULL, m_unk10);
    serializer.SerializeVec2(NULL, m_unk18);
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk400))
    {
        serializer.SerializeS32(NULL, m_unk8);
        serializer.SerializeS32(NULL, m_unkC);
    }
    serializer.EndCondition();
}

void FriseConfig::Texture::SerializeMembers(Serializer& serializer, u32 flags)
{
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk100))
    {
        serializer.SerializePathPointer(NULL, m_material.GetTexturePath(0));
    }
    serializer.EndCondition();
    SerializeMember(serializer, m_material, flags);
    serializer.SerializeId(NULL, m_id);
    serializer.SerializePath(NULL, m_collisionMaterial);
    serializer.SerializeColorInteger(NULL, reinterpret_cast<ColorInteger&>(m_color));
    serializer.SerializeF32(NULL, m_fillHeight);
    SerializeMember(serializer, m_collision, flags);
    serializer.SerializeVec2(NULL, m_speed);
    serializer.SerializeF32(NULL, m_angularSpeed);
    serializer.SerializeS32(NULL, m_hasSecondLayer);
    serializer.SerializeVec2(NULL, m_secondScale);
    serializer.SerializeVec2(NULL, m_secondSpeed);
    serializer.SerializeF32(NULL, m_secondAngularSpeed);
    serializer.SerializeU8(NULL, m_unk68);
    serializer.SerializeU8(NULL, m_unk69);
}

inline void FriseConfig::Collision::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeS32(NULL, m_isSolid);
    serializer.SerializeF32(NULL, m_height);
    serializer.SerializeVec2(NULL, m_unk8);
    serializer.SerializeVec2(NULL, m_unk10);
    serializer.SerializeS32(NULL, m_isReversed);
    serializer.SerializeU32(NULL, m_secondSide);
    serializer.SerializeF32(NULL, m_unk20);
    serializer.SerializeF32(NULL, m_unk28);
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk400))
    {
        serializer.SerializeS32(NULL, m_unk24);
    }
    serializer.EndCondition();
}

inline void FriseConfig::Fill::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeF32(NULL, m_smoothness);
    serializer.SerializeF32(NULL, m_height);
    serializer.Unk80(NULL, reinterpret_cast<u32&>(m_angle));
    serializer.SerializeVec2(NULL, m_size);
    serializer.SerializeId(NULL, m_textureId);
    serializer.SerializeF32(NULL, m_depth);
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk400))
    {
        serializer.SerializeS32(NULL, m_isSmooth);
        serializer.SerializeS32(NULL, m_texture);
    }
    serializer.EndCondition();
}

inline void FriseConfig::Wave::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeF32(NULL, m_unk0);
    serializer.Unk80(NULL, reinterpret_cast<u32&>(m_unk4));
    serializer.SerializeF32(NULL, m_unk8);
    serializer.SerializeF32(NULL, m_unkC);
    serializer.SerializeF32(NULL, m_unk10);
    serializer.SerializeF32(NULL, m_unk14);
    serializer.SerializeF32(NULL, m_unk18);
    serializer.SerializeF32(NULL, m_unk1C);
    serializer.SerializeF32(NULL, m_unk20);
    serializer.SerializeS32(NULL, m_hasAngle);
    serializer.Unk80(NULL, reinterpret_cast<u32&>(m_angle));
}

void FriseConfig::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void FriseConfig::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    TemplatePickable::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializePath(NULL, m_path);
    serializer.SerializePath(NULL, m_lastMaterial);
    serializer.SerializePath(NULL, m_firstMaterial);
    serializer.SerializeF32(NULL, m_origin);
    serializer.SerializeId(NULL, m_unk78);
    serializer.SerializeS32(NULL, m_unkD4);
    serializer.SerializeF32(NULL, m_unk120);
    serializer.SerializeF32(NULL, m_unk124.m_x);
    serializer.SerializeF32(NULL, m_unk124.m_y);
    serializer.SerializeU32(NULL, m_kind);
    serializer.SerializeF32(NULL, m_unk130);
    serializer.SerializeF32(NULL, m_unk134);
    serializer.SerializeF32(NULL, m_unk100);
    serializer.Unk80(NULL, reinterpret_cast<u32&>(m_unk104));
    serializer.SerializeS32(NULL, m_unk108);
    serializer.SerializeS32(NULL, m_unk10C);
    serializer.SerializeS32(NULL, m_unk110);
    serializer.SerializeF32(NULL, m_cornerSmoothness);
    serializer.SerializeF32(NULL, m_overlayScale);
    serializer.SerializeF32(NULL, m_overlayDensity);
    SerializeMember(serializer, m_collision, flags);
    SerializeMember(serializer, m_fill, flags);
    serializer.SerializeF32(NULL, m_unkDC);
    serializer.SerializeF32(NULL, m_unkE0);
    serializer.SerializeF32(NULL, m_unkE8);
    serializer.SerializeF32(NULL, m_unkE4);
    serializer.SerializeF32(NULL, m_unkEC);
    serializer.SerializeF32(NULL, m_unkF0);
    serializer.SerializeF32(NULL, m_jointGap);
    serializer.SerializeF32(NULL, m_jointScale);
    serializer.SerializeS32(NULL, m_areJointsTurned);
    serializer.Unk80(NULL, reinterpret_cast<u32&>(m_jointAngle));
    serializer.SerializeVec2(NULL, m_endScale);
    serializer.SerializeColorInteger(NULL, m_unk1CC);
    SerializeVector(serializer, m_textures, flags);
    SerializeMember(serializer, m_wave, flags);
    SerializeMember(serializer, m_fluid, flags);
    serializer.SerializeF32(NULL, m_unk138);
    serializer.SerializeS32(NULL, m_unk13C);
    serializer.SerializeS32(NULL, m_unk140);
    serializer.SerializeS32(NULL, m_areEndsInLine);
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk200))
    {
        serializer.SerializeId(NULL, m_directionIds[0]);
        serializer.SerializeId(NULL, m_directionIds[1]);
        serializer.SerializeId(NULL, m_directionIds[2]);
        serializer.SerializeId(NULL, m_directionIds[3]);
        serializer.SerializeId(NULL, m_directionIds[4]);
        serializer.SerializeId(NULL, m_directionIds[5]);
        serializer.SerializeId(NULL, m_directionIds[6]);
        serializer.SerializeId(NULL, m_directionIds[7]);
        serializer.SerializeId(NULL, m_directionIds[8]);
        serializer.SerializeId(NULL, m_directionIds[9]);
        serializer.SerializeId(NULL, m_directionIds[10]);
        serializer.SerializeId(NULL, m_directionIds[11]);
        serializer.SerializeId(NULL, m_directionIds[12]);
        serializer.SerializeId(NULL, m_directionIds[13]);
        serializer.SerializeId(NULL, m_directionIds[14]);
        serializer.SerializeId(NULL, m_directionIds[15]);
    }
    serializer.EndCondition();
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk400))
    {
        serializer.SerializeS32(NULL, m_unk290);
        serializer.SerializeS32(NULL, m_isPrepared);
        SerializeNumbers(serializer, m_directionTextures);
        SerializeNumbers(serializer, m_sideTextures);
        serializer.SerializeS32(NULL, m_areBendsSmooth);
    }
    serializer.EndCondition();
    SerializeMember(serializer, m_parameters, flags);
}

void FriseConfig::SetDefaults()
{
    m_unkD4 = 1;
    m_unk120 = 1.5f;
    m_unk124.m_x = 2.0f;
    m_unk124.m_y = 2.0f;
    m_kind = Kind_Unk1;
    m_unk13C = 0;
    m_unk140 = 0;
    m_areEndsInLine = 0;
    m_unk130 = 0.1f;
    m_unk134 = 1.2f;
    m_areBendsSmooth = 0;
    m_cornerSmoothness = FLT_MAX;
    m_origin = 0.5f;
    m_unk290 = -1;
    m_unkDC = 0.0f;
    m_unkE0 = 0.0f;
    m_unkE4 = 0.0f;
    m_unkE8 = 0.0f;
    m_unkEC = 0.0f;
    m_unkF0 = 0.0f;
    m_jointGap = 1.0f;
    m_jointScale = 1.0f;
    m_areJointsTurned = 0;
    m_unk100 = 0.75f;
    m_unk1CC = ColorInteger(0);
    m_unk108 = 0;
    m_unk10C = 0;
    m_unk110 = 1;
    m_overlayScale = 1.0f;
    m_overlayDensity = 1.0f;
    m_isPrepared = 0;
    m_unkD0 = 0;
    m_unk138 = FLT_MAX;
    m_unkC4 = NULL;
    m_unkC8 = NULL;
    m_unkCC = NULL;
    m_unk104 = Angle(0.7853982f);
    m_jointAngle = Angle(0.0f);
    m_endScale = Vec2::c_one;
    m_directionTextures.resize(c_directionCount + 1, s32(-1));
    m_sideTextures.resize(Corner_Count, s32(-1));
    m_directionIds.resize(c_directionCount + 1);
    m_parameters = PrimitiveParameters::c_default;
    m_fluid.m_fluidParts.resize(1);
}

FriseConfig::Texture::Texture()
    : m_color(0xFFFFFFFF), m_speed(Vec2::c_zero), m_angularSpeed(0.0f), m_hasSecondLayer(0), m_secondScale(Vec2::c_one),
      m_secondSpeed(Vec2::c_zero), m_secondAngularSpeed(0.0f), m_fillHeight(FLT_MAX), m_unk68(0xFF), m_unk69(0xFF), m_collisionObject(NULL)
{
}

FriseConfig::Texture::~Texture() {}

FriseConfig::~FriseConfig() {}

inline bbool FriseConfig::Texture::Load(ResourceSet* resources)
{
    bbool isLoaded = 1;
    m_material.Load(resources);
    if (!m_collisionMaterial.IsDefault())
    {
        m_collisionObject = g_gameMaterials->Load(m_collisionMaterial);
        if (!m_collisionObject)
            isLoaded = 0;
    }
    return isLoaded;
}

inline void FriseConfig::Texture::SetCollisionMaterial(const Path& path)
{
    if (!(m_collisionMaterial == path))
    {
        if (m_collisionObject)
        {
            g_gameMaterials->Unload(m_collisionObject);
            m_collisionObject = NULL;
        }
        m_collisionMaterial = path;
        if (!m_collisionMaterial.IsDefault())
            m_collisionObject = g_gameMaterials->Load(m_collisionMaterial);
    }
}

bbool FriseConfig::Load(bbool unk)
{
    bbool isLoaded = TemplatePickable::Load(unk);
    StringId* ids = &m_directionIds[0];
    ids[c_directionCount] = ids[0];
    ResourceSet* resources = GetResourceSet();
    if (!m_path.IsDefault())
    {
        m_unkC4 = g_gameMaterials->Load(m_path);
        if (!m_unkC4)
            isLoaded = 0;
    }
    if (!m_lastMaterial.IsDefault())
    {
        m_unkC8 = g_gameMaterials->Load(m_lastMaterial);
        if (!m_unkC8)
            isLoaded = 0;
    }
    if (!m_firstMaterial.IsDefault())
    {
        m_unkCC = g_gameMaterials->Load(m_firstMaterial);
        if (!m_unkCC)
            isLoaded = 0;
    }
    u32 textureCount = m_textures.size();
    for (u32 i = 0; i < textureCount; ++i)
    {
        Texture& texture = m_textures[i];
        isLoaded &= texture.Load(resources);
        if (!m_path.IsDefault() && texture.m_collisionMaterial.IsDefault())
            texture.SetCollisionMaterial(m_path);
    }
    u32 partCount = m_fluid.m_fluidParts.size();
    for (u32 i = 0; i < partCount; ++i)
    {
        FluidPartConfig& part = m_fluid.m_fluidParts[i];
        if (!part.m_unk14.IsDefault())
        {
            part.m_unk44 = g_gameMaterials->Load(part.m_unk14);
            if (!part.m_unk44)
                isLoaded = 0;
        }
        if (!part.m_unk2C.IsDefault())
        {
            part.m_unk48 = g_gameMaterials->Load(part.m_unk2C);
            if (!part.m_unk48)
                isLoaded = 0;
        }
    }
    if (!m_isPrepared)
    {
        Prepare();
        m_isPrepared = 1;
    }
    return isLoaded;
}

void FriseConfig::Prepare()
{
    LimitValues();
    FindTextures();
}

void FriseConfig::Unload(bbool unk)
{
    ResourceSet* resources = GetResourceSet();
    for (u32 i = 0; i < m_fluid.m_fluidParts.size(); ++i)
    {
        FluidPartConfig& part = m_fluid.m_fluidParts[i];
        if (part.m_unk44)
            g_gameMaterials->Unload(part.m_unk44);
        if (part.m_unk48)
            g_gameMaterials->Unload(part.m_unk48);
    }
    for (u32 i = 0; i < m_textures.size(); ++i)
    {
        Texture& texture = m_textures[i];
        texture.m_material.Unload(resources);
        if (!texture.m_collisionMaterial.IsDefault() && texture.m_collisionObject)
            g_gameMaterials->Unload(texture.m_collisionObject);
    }
    if (m_unkCC)
        g_gameMaterials->Unload(m_unkCC);
    if (m_unkC8)
        g_gameMaterials->Unload(m_unkC8);
    if (m_unkC4)
        g_gameMaterials->Unload(m_unkC4);
    TemplatePickable::Unload(unk);
}

// low, or x if it is larger
static inline f32 RaiseToLow(const f32& x, const f32& low)
{
    f32 b = x;
    f32 a = low;
    return Select(a - b, a, b);
}
// The same, or the nearest number that isn't outside
static inline f32 LimitLow(f32 x, const f32& low) { return Max(x, low); }
static inline f32 LimitBoth(const f32& x, const f32& low, const f32& high) { return Min(Max(x, low), high); }

void FriseConfig::LimitValues()
{
    if (m_kind >= Kind_Count)
        m_kind = Kind_Unk1;
    else if (m_kind == Kind_Unk12)
        m_origin = 0.5f;
    m_unk130 = RaiseToLow(m_unk130, 0.0f);
    m_unk134 = RaiseToLow(m_unk134, 0.0f);
    m_unk124.m_x = LimitLow(m_unk124.m_x, 0.0f);
    m_unk124.m_y = LimitLow(m_unk124.m_y, 0.0f);
    m_unk100 = LimitBoth(m_unk100, 0.0f, 1.0f);
    m_jointScale = Max(m_jointScale, 0.0f);
    m_endScale.m_x = Max(m_endScale.m_x, 0.0f);
    m_endScale.m_y = Max(m_endScale.m_y, 0.0f);
    m_jointGap = 0.5f * LimitLow(m_jointGap, 0.0f);
    m_unk104.m_radians = Min(LimitLow(m_unk104.m_radians, 0.0f), 1.5707964f);
    m_jointAngle.m_radians = Min(LimitLow(m_jointAngle.m_radians, 0.0f), 3.1415927f);
    if (FLT_MAX != m_cornerSmoothness)
    {
        m_cornerSmoothness = LimitBoth(m_cornerSmoothness, 0.0f, 10.0f);
        m_areBendsSmooth = 1;
    }
    if (FLT_MAX != m_fill.m_smoothness)
    {
        m_fill.m_smoothness = LimitBoth(m_fill.m_smoothness, 0.0f, 10.0f);
        m_fill.m_isSmooth = 1;
    }
    if (m_unk120 < 1.0f)
        m_unk120 = 1.0f;
    else if (m_unk120 >= 1.4f && m_unk120 <= 1.51f)
        m_unk120 = 1.4142135f;
    m_origin = LimitBoth(m_origin, 0.0f, 1.0f);
    if (FLT_MAX != m_collision.m_unk28)
    {
        m_collision.m_unk28 = LimitBoth(m_collision.m_unk28, 0.0f, 10.0f);
        m_collision.m_unk24 = 1;
    }
    m_collision.m_unk20 = LimitLow(m_collision.m_unk20, 0.01f);
    if (FLT_MAX != m_unk138)
        m_unk138 *= 0.017453292f;
    if (m_kind == Kind_Fluid || m_kind == Kind_Unk7)
    {
        m_fluid.m_wavePointsPerLine = Max(m_fluid.m_wavePointsPerLine, u32(1));
        m_fluid.m_unk264 = Min(u32(2), Max(m_fluid.m_unk264, u32(1)));
        m_fluid.m_waveCount = Min(u32(3), Max(m_fluid.m_waveCount, u32(1)));
        for (u32 i = 0; i < m_fluid.m_waveCount; ++i)
        {
            FluidPartConfig& part = m_fluid.m_fluidParts[i];
            part.m_hasUnk60 = -FLT_MAX != part.m_unk60;
        }
    }
    u32 count = m_textures.size();
    for (u32 i = 0; i < count; ++i)
    {
        Texture& texture = m_textures[i];
        if (FLT_MAX == texture.m_fillHeight)
            texture.m_fillHeight = m_fill.m_height;
        if (u32(texture.m_collision.m_isSolid) == u32(-1))
            texture.m_collision.m_isSolid = m_collision.m_isSolid;
        if (FLT_MAX == texture.m_collision.m_height)
            texture.m_collision.m_height = m_collision.m_height;
        if (FLT_MAX != texture.m_collision.m_unk10.m_x)
        {
            texture.m_collision.m_unk10.m_x = LimitBoth(texture.m_collision.m_unk10.m_x, 0.0f, 1.0f);
            texture.m_collision.m_unk10.m_y = LimitBoth(texture.m_collision.m_unk10.m_y, 0.0f, 1.0f);
        }
        if (FLT_MAX != texture.m_collision.m_unk18.m_x)
        {
            texture.m_collision.m_unk18.m_x = LimitBoth(texture.m_collision.m_unk18.m_x, 0.0f, 1.0f);
            texture.m_collision.m_unk18.m_y = LimitBoth(texture.m_collision.m_unk18.m_y, 0.0f, 1.0f);
        }
        if (texture.m_unk68 == 0xFF)
            texture.m_unk68 = texture.m_colorParts[3];
        if (texture.m_unk69 == 0xFF)
            texture.m_unk69 = texture.m_colorParts[3];
        texture.m_speed.m_x *= -1.0f;
        texture.m_secondSpeed.m_x *= -1.0f;
    }
}

void FriseConfig::FindTextures()
{
    u32 count = m_textures.size();
    u32 first = -1;
    if (m_fill.m_textureId.IsValid())
    {
        for (u32 i = 0; i < count; ++i)
        {
            if (m_textures[i].m_id == m_fill.m_textureId)
            {
                m_fill.m_texture = i;
                if (first != u32(-1))
                    break;
            }
            else if (!m_textures[i].GetPath().IsDefault())
            {
                first = i;
                if (m_fill.m_texture != -1)
                    break;
            }
        }
    }
    for (u32 i = 0; i < c_directionCount + 1; ++i)
    {
        m_directionTextures[i] = -1;
        StringId id = m_directionIds[i];
        if (!id.IsValid())
            m_directionTextures[i] = first;
        else
        {
            for (u32 j = 0; j < count; ++j)
            {
                if (id == m_textures[j].m_id)
                {
                    m_directionTextures[i] = j;
                    break;
                }
            }
        }
    }
    m_unk290 = -1;
    for (u32 i = 0; i < count; ++i)
    {
        Texture& texture = m_textures[i];
        u32 id = texture.m_id.GetValue();
        if (id == 0xE8CC3134)
        {
            m_sideTextures[Corner_Unk0] = i;
            SortCollision(texture.m_collision);
        }
        else if (id == 0x747C91F9)
        {
            TextureCollision& collision = texture.m_collision;
            m_sideTextures[Corner_Unk1] = i;
            Vec2 a = collision.m_unk18;
            collision.m_unk18.m_x = 1.0f - a.m_y;
            collision.m_unk18.m_y = a.m_x;
            a = collision.m_unk10;
            collision.m_unk10.m_x = 1.0f - a.m_y;
            collision.m_unk10.m_y = a.m_x;
            SortCollision(collision);
        }
        else if (id == 0xD8EAAA53)
        {
            TextureCollision& collision = texture.m_collision;
            m_sideTextures[Corner_Unk2] = i;
            Vec2 a = collision.m_unk18;
            collision.m_unk18.m_x = a.m_y;
            collision.m_unk18.m_y = 1.0f - a.m_x;
            a = collision.m_unk10;
            collision.m_unk10.m_x = a.m_y;
            collision.m_unk10.m_y = 1.0f - a.m_x;
            SortCollision(collision);
        }
        else if (id == 0x04736D33)
        {
            TextureCollision& collision = texture.m_collision;
            m_sideTextures[Corner_Unk3] = i;
            Vec2 a = collision.m_unk18;
            collision.m_unk18.m_x = 1.0f - a.m_x;
            collision.m_unk18.m_y = 1.0f - a.m_y;
            a = collision.m_unk10;
            collision.m_unk10.m_x = 1.0f - a.m_x;
            collision.m_unk10.m_y = 1.0f - a.m_y;
            SortCollision(collision);
        }
        else if (id == 0x918F7260)
            m_unk290 = i;
    }
}

void FriseConfig::SortCollision(TextureCollision& x)
{
    Vec2 a = x.m_unk18;
    a.m_x = 1.0f - a.m_x;
    if (a.m_y > a.m_x)
    {
        x.m_unkC = 1;
        x.m_unk18.m_x = a.m_y - a.m_x;
        x.m_unk18.m_y = a.m_x;
    }
    else
    {
        x.m_unkC = 0;
        x.m_unk18.m_x = a.m_x - a.m_y;
        x.m_unk18.m_y = a.m_y;
    }
    a = x.m_unk10;
    if (a.m_x > a.m_y)
    {
        x.m_unk8 = 1;
        x.m_unk10.m_x = a.m_x - a.m_y;
        x.m_unk10.m_y = 1.0f - a.m_x;
    }
    else
    {
        x.m_unk8 = 0;
        x.m_unk10.m_x = a.m_y - a.m_x;
        x.m_unk10.m_y = 1.0f - a.m_y;
    }
}

}  // namespace engine
