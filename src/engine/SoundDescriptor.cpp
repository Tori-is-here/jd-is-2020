#include "SoundDescriptor.h"

#include "Engine.h"
#include "PathVector.h"
#include "Serializer.h"
#include "SoundCategories.h"
#include "SoundModifier.h"

namespace engine {

static inline void DescribeValue(Serializer& serializer, u32 value)
{
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(value, NULL);
}

void SoundDescriptor_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SoundDescriptor_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeId(NULL, m_name);
    serializer.Unk9C(NULL, reinterpret_cast<u32&>(m_volume));
    serializer.SerializeId(NULL, m_category);
    serializer.SerializeId(NULL, m_unkAC);
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_unkB4));
    DescribeValue(serializer, UnkB4_Unk0);
    DescribeValue(serializer, UnkB4_Unk1);
    DescribeValue(serializer, UnkB4_Unk2);
    DescribeValue(serializer, UnkB4_Unk3);
    serializer.EndEnum();
    serializer.SerializeU32(NULL, m_unkB8);
    serializer.SerializeS32(NULL, m_isStream);
    serializer.SerializeS32(NULL, m_unkC8);
    SerializePaths(serializer, m_files);
    SerializePaths(serializer, m_firstFiles);
    SerializePaths(serializer, m_middleFiles);
    SerializePaths(serializer, m_lastFiles);
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_middleMode));
    DescribeValue(serializer, MiddleMode_First);
    DescribeValue(serializer, MiddleMode_Shuffle);
    DescribeValue(serializer, MiddleMode_Random);
    serializer.EndEnum();
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_stopMode));
    DescribeValue(serializer, StopMode_PlayEnd);
    DescribeValue(serializer, StopMode_FadeOut);
    serializer.EndEnum();
    SerializeMember(serializer, m_params, flags);
    serializer.SerializeU32(NULL, m_unkBC);
    serializer.SerializeU32(NULL, m_unkC0);
    serializer.SerializeS32(NULL, m_unkCC);
}

SoundDescriptor_Template::SoundDescriptor_Template()
    : m_middleMode(MiddleMode_First),
      m_stopMode(StopMode_PlayEnd),
      m_isStream(0),
      m_unkAC(StringId::c_invalid),
      m_unkB0(-1),
      m_unkB4(UnkB4_Unk0),
      m_unkB8(u32(-1)),
      m_unkBC(0),
      m_unkC0(u32(-1)),
      m_isLoaded(0),
      m_unkC8(0),
      m_unkCC(0)
{
}

SoundDescriptor_Template::~SoundDescriptor_Template() {}

void SoundDescriptor_Template::Load()
{
    m_isLoaded = 1;
    SoundManager* sound = GetSound();
    if (!sound->m_isReady)
    {
        m_isLoaded = 0;
        return;
    }
    if (m_unkAC.IsValid())
        m_unkB0 = sound->m_categories->Find(m_unkAC);
    m_params.Load();
    if (m_params.m_playMode == SoundParams::PlayMode_Sequence)
    {
        m_paths.clear();
        u32 count = m_firstFiles.size() + m_middleFiles.size() + m_lastFiles.size();
        m_paths.resize(count);
        for (u32 i = 0; i < m_firstFiles.size(); ++i)
            m_paths[i] = m_firstFiles[i];
        for (u32 i = 0; i < m_middleFiles.size(); ++i)
            m_paths[i + m_firstFiles.size()] = m_middleFiles[i];
        for (u32 i = 0; i < m_lastFiles.size(); ++i)
            m_paths[m_firstFiles.size() + i + m_middleFiles.size()] = m_lastFiles[i];
    }
    else
        m_paths = m_files;
}

void SoundDescriptor_Template::Unload()
{
    m_isLoaded = 0;
    m_paths.Release();
    m_files.Release();
    m_firstFiles.Release();
    m_middleFiles.Release();
    m_lastFiles.Release();
}

void SoundDescriptor_Template::SetInBlock() { m_params.m_inBlock = 1; }

void SoundParams::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SoundParams::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeU32(NULL, m_unk0);
    serializer.SerializeS32(NULL, m_loops);
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_playMode));
    DescribeValue(serializer, PlayMode_First);
    DescribeValue(serializer, PlayMode_Random);
    DescribeValue(serializer, PlayMode_RandomOther);
    DescribeValue(serializer, PlayMode_Shuffle);
    DescribeValue(serializer, PlayMode_Next);
    DescribeValue(serializer, PlayMode_Input);
    DescribeValue(serializer, PlayMode_Sequence);
    serializer.EndEnum();
    serializer.SerializeId(NULL, m_input);
    serializer.Unk9C(NULL, reinterpret_cast<u32&>(m_unk10));
    serializer.Unk9C(NULL, reinterpret_cast<u32&>(m_unk14));
    serializer.SerializeF32(NULL, m_unk30);
    serializer.SerializeF32(NULL, m_unk34);
    serializer.SerializeF32(NULL, m_unk18);
    serializer.SerializeF32(NULL, m_unk1C);
    serializer.SerializeF32(NULL, m_unk20);
    serializer.SerializeF32(NULL, m_unk24);
    serializer.SerializeF32(NULL, m_unk28);
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_unk2C));
    DescribeValue(serializer, 0);
    DescribeValue(serializer, 1);
    DescribeValue(serializer, 2);
    DescribeValue(serializer, 3);
    serializer.EndEnum();
    serializer.SerializeU32(NULL, m_unk44);
    serializer.SerializeU32(NULL, m_unk48);
    serializer.SerializeS32(NULL, m_unk4C);
    serializer.SerializeU32(NULL, m_unk50);
    ObjectFactory* factory = &GetSound()->m_modifierFactory;
    SerializeObjects(serializer, m_modifiers, factory, flags);
}

SoundParams::SoundParams()
    : m_unk0(1),
      m_loops(0),
      m_playMode(PlayMode_First),
      m_unk18(1.0f),
      m_unk1C(1.0f),
      m_unk20(0.0f),
      m_unk24(0.0f),
      m_unk28(0.0f),
      m_unk2C(2),
      m_unk30(0.0f),
      m_unk34(0.0f),
      m_unk44(u32(-1)),
      m_unk48(u32(-1)),
      m_unk4C(0),
      m_unk50(0),
      m_inBlock(0)
{
}

SoundParams::~SoundParams()
{
    // Objects in a block aren't freed one by one
    if (!m_inBlock)
    {
        for (u32 i = 0; i < m_modifiers.size(); ++i)
        {
            delete m_modifiers[i];
            m_modifiers[i] = NULL;
        }
        m_modifiers.clear();
    }
}

void SoundParams::Load()
{
    for (u32 i = 0; i < m_modifiers.size(); ++i)
        m_modifiers[i]->Load();
}

}  // namespace engine
