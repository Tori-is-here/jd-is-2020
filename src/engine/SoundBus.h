#ifndef ENGINE_SOUND_BUS_H
#define ENGINE_SOUND_BUS_H

#include "SoundFilter.h"
#include "SoundInstance.h"
#include "StringId.h"

namespace engine {

struct SoundBus_Template;

// Changes how the voices that play to it sound. The names are guesses
class SoundBus {
public:
    enum State {
        State_Unk0,
        State_Unk1,
        State_FadeIn,
        State_FadeOut
    };

    SoundBus();
    virtual ~SoundBus();
    // The getters add the values of the parents
    virtual void SetCurrentVolume(f32 decibels);
    virtual f32 GetVolume();
    virtual bbool IsVolumeChanged();
    virtual void SetPitch(f32 x);
    virtual f32 GetPitch();
    virtual bbool IsPitchChanged();
    virtual void SetFilter(const SoundFilter& x);
    virtual SoundFilter GetFilter();
    virtual bbool IsFilterChanged();
    // How much is sent to the hardware's effects
    virtual void SetEffect(u32 i, f32 decibels);
    virtual f32 GetEffect(u32 i);
    virtual bbool IsEffectChanged(u32 i);
    virtual void Update(f32 seconds);

    void SetVolume(f32 decibels, f32 time);
    void AddFilter(const SoundFilter& x, f32 time);
    // Slowly get silent, or as loud as before
    void FadeIn(f32 time);
    void FadeOut(f32 time);
    void SetPitch(f32 x, f32 time);
    void SetEffect(u32 i, f32 decibels, f32 time);
    void SetParent(SoundBus* x) { m_parent = x; }
    SoundBus* GetParent() const { return m_parent; }
    State GetState() const { return m_state; }

private:
    SoundBus* m_parent;
    u8 m_unk8[0x20];
    State m_state;
    u8 m_unk2C[0xF4];
};

// A bus of the game's settings
class NamedSoundBus : public SoundBus {
public:
    explicit NamedSoundBus(const SoundBus_Template* x);
    virtual ~NamedSoundBus();

    u32 GetOutputs() const { return m_outputs; }
    void SetOutputs(u32 x) { m_outputs = x; }
    const SoundBus_Template* GetTemplate() const { return m_template; }
    // Whether it is heard at the television
    u32 GetMainOutput() const { return m_outputs & SoundOutputs_Main; }

private:
    const SoundBus_Template* m_template;
    u32 m_outputs;
};

}  // namespace engine

#endif  // ENGINE_SOUND_BUS_H
