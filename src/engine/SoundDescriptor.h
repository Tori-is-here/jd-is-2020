#ifndef ENGINE_SOUND_DESCRIPTOR_H
#define ENGINE_SOUND_DESCRIPTOR_H

#include "ObjectFactory.h"
#include "Path.h"
#include "SmallVector.h"
#include "SoundHandle.h"
#include "StringId.h"
#include "Vector.h"

namespace engine {

class Serializer;
class SoundComponent;
class SoundModifier_Template;

// How a sound is played. Most names in this file are guesses
struct SoundParams {
    enum PlayMode {
        PlayMode_First,
        PlayMode_Random,
        PlayMode_RandomOther,  // not the same one twice
        PlayMode_Shuffle,      // each one once
        PlayMode_Next,
        PlayMode_Input,
        PlayMode_Sequence  // the first ones, the middle ones and the last ones
    };

    SoundParams();
    ~SoundParams();

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    u32 m_unk0;
    bbool m_loops;
    PlayMode m_playMode;
    StringId m_input;
    Volume m_unk10;
    Volume m_unk14;
    f32 m_unk18;
    f32 m_unk1C;
    f32 m_unk20;
    f32 m_unk24;
    f32 m_unk28;
    u32 m_unk2C;  // an enumeration
    f32 m_unk30;
    f32 m_unk34;
    Vector<SoundModifier_Template*> m_modifiers;
    u32 m_unk44;
    u32 m_unk48;
    bbool m_unk4C;
    u32 m_unk50;
    bbool m_inBlock;
};

// The files of a sound, and how they are played
struct SoundDescriptor_Template {
    enum UnkB4 {
        UnkB4_Unk0,
        UnkB4_Unk1,
        UnkB4_Unk2,
        UnkB4_Unk3  // it is used again if it is played already
    };

    static const char* GetTypeName() { return GetName(); }
    static const char* GetName();

    SoundDescriptor_Template();
    ~SoundDescriptor_Template();

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);
    void Load();
    void Unload();
    void SetInBlock();

    const Vector<Path>& GetPaths() const { return m_paths; }

    Vector<Path> m_paths;  // all of the ones below
    Vector<Path> m_files;
    Vector<Path> m_firstFiles;
    Vector<Path> m_middleFiles;
    Vector<Path> m_lastFiles;
    u32 m_unk3C;  // an enumeration
    u32 m_unk40;  // an enumeration
    StringId m_name;
    Volume m_volume;
    StringId m_category;
    SoundParams m_params;
    bbool m_isStream;
    StringId m_unkAC;
    s32 m_unkB0;
    UnkB4 m_unkB4;
    u32 m_unkB8;
    u32 m_unkBC;
    u32 m_unkC0;
    bbool m_isLoaded;
    bbool m_unkC8;
    bbool m_unkCC;
};

// Chooses which file is played next
class SoundSequence {
public:
    SoundSequence() : m_current(u32(-1)), m_component(NULL), m_unk1C(StringId::c_invalid), m_unk20(0) {}

    ~SoundSequence();

    void SetComponent(SoundComponent* x) { m_component = x; }
    u32 GetNext();
    void Restart();

private:
    SmallVector<u32, 1, 5> m_order;
    u32 m_current;
    SoundComponent* m_component;
    StringId m_unk1C;
    u32 m_unk20;
};

}  // namespace engine

#endif  // ENGINE_SOUND_DESCRIPTOR_H
