#ifndef ENGINE_SOUND_INSTANCE_H
#define ENGINE_SOUND_INSTANCE_H

#include "ObjectReference.h"
#include "SmallVector.h"
#include "SoundDescriptor.h"
#include "SoundHandle.h"
#include "TextureReference.h"
#include "Vec.h"

namespace engine {

class SoundBus;
class SoundCategory;
class SoundModifier;

// The names in this file are guesses

// Sets a number that another thread reads
inline void AtomicSet(volatile s32* x, s32 value)
{
    register volatile s32* p = x;
    register s32 old;
    register s32 next = value;
    asm
    {
    retry:
        lwarx old, 0, p
        stwcx. next, 0, p
        bne retry
    }
}

// Gives the number that it had before
inline u32 AtomicIncrement(volatile u32* x)
{
    register volatile u32* p = x;
    register u32 old;
    register u32 next;
    asm
    {
    retry:
        lwarx old, 0, p
        addi next, old, 1
        stwcx. next, 0, p
        bne- retry
    }
    return old;
}

// Turns loudness from 0 to 1 into decibels
class SoundDecibels {
public:
    static SoundDecibels* Get();

    f32 GetDecibels(f32 x);
};

// How a voice plays its sound
struct VoiceParams {
    VoiceParams(u32 unk, bbool loops, bbool unk2, f32 offset);

    u32 m_flags;
    f32 m_offset;
};

// Something that the sound hardware plays
class Voice {
public:
    enum StartMode {
        StartMode_Free,
        StartMode_Synchronized
    };

    virtual ~Voice();
    virtual void Unk0C() = 0;
    virtual void Unk10() = 0;
    virtual void Unk14() = 0;
    virtual void Unk18() = 0;
    virtual void Unk1C() = 0;
    virtual void SetBus(SoundBus* x) = 0;
    virtual bbool Open(void* data, const VoiceParams& params) = 0;
    virtual void Unk28() = 0;
    virtual bbool IsFree() = 0;
    virtual void Unk30() = 0;
    virtual void Start() = 0;
    virtual void Unk38() = 0;
    virtual void Unk3C() = 0;
    virtual void Unk40() = 0;
    virtual void Close() = 0;
    virtual void Pause() = 0;
    virtual void Resume() = 0;
    virtual bbool IsPlaying() = 0;

    void Unk5D64A0();
    void SetVolume(f32 decibels);

    // Whether it waits for others, which start at the same time
    bbool IsSynchronized() const { return m_isSynchronized != 0; }
    void Synchronize(s32 x)
    {
        m_isSynchronized = 1;
        AtomicSet(&m_unk5C, x);
    }
    void StopSynchronizing()
    {
        m_isSynchronized = 0;
        AtomicSet(&m_unk5C, 0);
    }

private:
    u8 m_unk4[0x54];
    bbool m_isSynchronized;
    volatile s32 m_unk5C;
    u8 m_unk60[0x58];
};

// Makes a sound louder and quieter
class BaseSoundInstance {
public:
    enum State {
        State_None,
        State_Ready,
        State_Waiting,
        State_Playing,
        State_Stopping,
        State_Stopped
    };

    BaseSoundInstance();
    virtual ~BaseSoundInstance() {}
    // The masks tell who pauses it
    virtual void Pause(f32 time, u32 mask);
    virtual void Resume(f32 time, u32 mask);
    virtual void OnPaused() {}
    virtual void OnResumed() {}
    virtual void Stop(f32 time) = 0;
    virtual void Close() = 0;
    virtual void StopNow() = 0;
    virtual void Update(f32 seconds) = 0;
    virtual bbool IsPlaying() = 0;
    // Whether it is deleted after it was played
    virtual bbool IsTemporary() = 0;
    virtual bbool Unk34() = 0;
    virtual u32 GetResourceCount() = 0;
    virtual TextureReference GetResource(u32 i) = 0;
    // The volume that it is played with, in decibels
    virtual f32 GetVolume() { return m_playedVolume; }
    virtual StringId GetCategory() = 0;
    virtual Voice* GetVoice() = 0;
    virtual Voice* GetFirstVoice() = 0;
    virtual void Synchronize(s32 x) = 0;
    virtual void StopSynchronizing() = 0;
    virtual bbool IsSynchronized() = 0;
    virtual void Unk5C() = 0;
    virtual void PauseVoice() = 0;
    virtual void ResumeVoice() = 0;

    void Reset(bbool keepsHandle);
    void FadeOut(f32 time);
    void Clear();
    void UpdateFades(f32 seconds);
    // In decibels
    f32 GetFadeVolume();
    void FadeIn();
    void SetFadeOut(f32 time);
    void RemoveFromCategories();
    f32 GetLoudness();
    void SetDelay(f32 delay, f32 random);
    void Unk34B358();
    void Unk34B3BC();
    void StartVoice();
    void Start();
    void SetPlaying();

    // From 0 to 1, while it is paused or goes on
    f32 GetPauseFade();
    // The same while it starts or stops
    f32 GetFade();

    f32 m_volume;
    f32 m_unk8;
    f32 m_playedVolume;
    SoundHandle m_handle;
    State m_state;
    bbool m_isPaused;
    u32 m_pauses;
    f32 m_pauseTime;  // that is left
    u32 m_pauseMask;
    f32 m_fadeTime;  // that is left
    f32 m_fadeInTime;
    f32 m_fadeOutTime;
    f32 m_unk34;
    SoundCategory* m_category;
    SoundCategory* m_actorCategory;
    f32 m_delay;
    bbool m_isStarting;
};

// A sound that a component plays
class SoundInstance : public BaseSoundInstance {
public:
    SoundInstance();
    virtual ~SoundInstance();
    virtual void Stop(f32 time);
    virtual void Close();
    virtual void StopNow();
    virtual void Update(f32 seconds);
    virtual bbool IsPlaying();
    virtual bbool Unk34() { return 0; }
    virtual u32 GetResourceCount();
    virtual TextureReference GetResource(u32 i);
    virtual StringId GetCategory();
    virtual Voice* GetVoice() { return NULL; }
    virtual Voice* GetFirstVoice() { return NULL; }
    virtual void Synchronize(s32 x) { GetVoice()->Synchronize(x); }
    virtual void StopSynchronizing() { GetVoice()->StopSynchronizing(); }
    virtual bbool IsSynchronized() { return GetFirstVoice()->IsSynchronized(); }
    virtual void Unk5C() { AtomicSet(&m_unkE8, 1); }
    virtual bbool Open(void* data, const VoiceParams& params) = 0;
    virtual void Unk6C();
    // Whether another sound can be played with it
    virtual bbool IsFree() = 0;
    virtual bbool IsActive();
    virtual void Unk78() = 0;

    void Init(ObjectReference actor, SoundComponent* component, u32 unk);
    const SoundDescriptor_Template* GetDescriptor() const;
    void SetResource(const TextureReference& x);

    TextureReference m_resource;
    u32 m_unk4C;
    Vec3 m_position;
    Vec3 m_unk5C;
    u8 m_unk68[0x30];
    f32 m_unk98;
    u32 m_unk9C;
    f32 m_unkA0;
    bbool m_unkA4;
    u32 m_unkA8;
    SoundSequence* m_sequence;
    u32 m_unkB0;
    s32 m_unkB4;
    s32 m_unkB8;
    u32 m_unkBC;
    u32 m_unkC0;
    bbool m_isSequence;
    bbool m_unkC8;
    u32 m_unkCC;
    SmallVector<SoundModifier*, 1, 5> m_modifiers;
    u32 m_unkE4;
    volatile s32 m_unkE8;
};

// A sound with a voice. They are used again
class VoiceInstance : public SoundInstance {
public:
    VoiceInstance();
    virtual ~VoiceInstance();
    virtual void Close();
    virtual bbool IsTemporary() { return 0; }
    virtual Voice* GetVoice();
    virtual Voice* GetFirstVoice();
    virtual void PauseVoice();
    virtual void ResumeVoice();
    virtual bbool Open(void* data, const VoiceParams& params);
    virtual bbool IsFree();
    virtual void Unk78() {}

    Voice* m_voice;
    bbool m_isUsed;
};

// A sound that is read while it is played
class StreamInstance : public SoundInstance {
public:
    StreamInstance(u32 count);
    virtual ~StreamInstance();
    virtual void Close();
    virtual bbool IsTemporary() { return 1; }
    virtual void PauseVoice();
    virtual void ResumeVoice();
    virtual bbool Open(void* data, const VoiceParams& params);
    virtual bbool IsFree();
    virtual void Unk78();

    u8 m_unkEC[0x148];
    Texture* m_stream;
    u8 m_unk238[8];
};

}  // namespace engine

#endif  // ENGINE_SOUND_INSTANCE_H
