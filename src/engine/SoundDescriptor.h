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
class SoundModifier;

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

    static const char* GetTypeName() { return GetName(); }
    static const char* GetName() NEVER_INLINE;

    SoundParams();
    ~SoundParams();

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);
    void Load();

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
    Vector<SoundModifier*> m_modifiers;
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

    // Where the middle files of a sequence begin
    enum MiddleMode {
        MiddleMode_First,
        MiddleMode_Shuffle,
        MiddleMode_Random
    };

    // How a sequence stops
    enum StopMode {
        StopMode_PlayEnd,  // after its last files
        StopMode_FadeOut
    };

    static const char* GetTypeName() { return GetName(); }
    static const char* GetName() NEVER_INLINE;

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
    MiddleMode m_middleMode;
    StopMode m_stopMode;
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

// The names are left out of this version
inline const char* SoundParams::GetName() { return NULL; }
inline const char* SoundDescriptor_Template::GetName() { return NULL; }

// Chooses which file is played next
class SoundSequence {
public:
    SoundSequence() : m_current(u32(-1)), m_component(NULL), m_category(StringId::c_invalid), m_unk20(0) {}

    ~SoundSequence();

    void SetComponent(SoundComponent* x) { m_component = x; }
    SoundComponent* GetComponent() const { return m_component; }
    u32 GetNext();
    // The middle files end after the current one
    void SkipMiddle();
    // One of the last files, or -1
    u32 GetNextLast();
    void Restart();
    // The id of the category that it is played in
    StringId GetCategory() const;

private:
    void Shuffle(u32 first, u32 last);

    SmallVector<u32, 1, 5> m_order;
    u32 m_current;
    SoundComponent* m_component;
    StringId m_category;  // used instead of the one that the descriptor has
    u32 m_unk20;
};

}  // namespace engine

#endif  // ENGINE_SOUND_DESCRIPTOR_H
