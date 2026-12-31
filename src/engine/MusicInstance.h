#ifndef ENGINE_MUSIC_INSTANCE_H
#define ENGINE_MUSIC_INSTANCE_H

#include "MusicTree.h"
#include "SoundInstance.h"
#include "WiiVoice.h"

namespace engine {

// Shows the last value that a thread has set to the others. The name is a guess
template <class T>
class Publisher {
public:
    void Set(const T& x)
    {
        u32 i = AtomicIncrement(&m_next) % m_capacity;
        m_values[i] = x;
        AtomicSet(&m_last, i);
    }

private:
    u32 m_capacity;
    volatile s32 m_last;
    volatile u32 m_next;
    T* m_values;
};

// Plays the sound files of the music
class MusicStream {
public:
    u32 Unk354784();
    void Unk35D908(u64 x);

private:
    u8 m_unk0[0x150];
};

// The voices that start together with the music
class MusicVoices {
public:
    bbool Add(Voice* voice, f32 volume, bbool unk);

private:
    u8 m_unk0[0x424];
};

// A music that is played. The names of the class and of most functions come from
// texts of the game. It never makes one, so that only the functions that the
// MusicManager calls are left
class MusicInstance : public BaseSoundInstance {
public:
    virtual void Stop(f32 fadeTime);
    virtual void Update(f32 seconds);
    virtual void Unk68() = 0;
    virtual void Unk6C() = 0;
    virtual void Unk70() = 0;
    virtual void Unk74() = 0;
    virtual void Play(StringId node, f32 fadeInTime, f32 fadeOutTime, f32 volume, bbool unk, bbool unk2, u32 unk3, bbool unk4);
    // Stops when the next part starts
    virtual void StopOnNext(bbool next);

    void Init(Music* music);
    // Whether nothing reads its files any more
    bbool IsFree();
    void Clear();
    // So that it can play another music
    void Reinit(u64 unk);
    void StopVoice();
    void PlayTransitionChild(MusicInstance* child, StringId node, f32 fadeInTime, f32 fadeOutTime, f32 volume, bbool unk, bbool unk2, u32 unk3);
    bbool IsStopping() const;
    void SetLinearVolume(f32 x);
    void Mute(bbool x);
    void SetBus(StringId name, SoundBus* bus);
    MusicPartResource* GetNextPart();
    // Plays a sound with the music
    bbool PlaySound(SoundHandle sound, f32 volume, bbool unk);

    u32 m_unk48;
    Music* m_music;
    MusicStream m_stream;
    WiiVoice m_voice;
    u8 m_unk258[0x530 - 0x1A0 - sizeof(WiiVoice)];
    StringId m_node;
    f32 m_unk534;
    f32 m_transitionTime;
    f32 m_nextVolumeDecibel;
    u32 m_unk540;
    bbool m_waitingToReinit;
    struct Position {
        Position() : m_unk0(0), m_unk4(0), m_unk8(0.0f) {}

        u32 m_unk0;
        u32 m_unk4;
        f32 m_unk8;
    };
    Publisher<Position> m_position;
    MusicPartResource* m_part;
    MusicPartResource* m_nextPart;
    u32 m_unk560;
    MusicInstance* m_transitionChild;
    MusicVoices m_voices;
    u32 m_unk98C;
    u32 m_id;  // of the music
    u8 m_unk994[8];
    bbool m_isMuted;
    u8 m_unk9A0[0xC];
    StringId m_bus;
};

}  // namespace engine

#endif  // ENGINE_MUSIC_INSTANCE_H
