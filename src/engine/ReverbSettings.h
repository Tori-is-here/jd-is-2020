#ifndef ENGINE_REVERB_SETTINGS_H
#define ENGINE_REVERB_SETTINGS_H

#include "AuxReverbParams.h"

namespace engine {

// The parameters of the sound engine's own reverbs. The names are guesses
class ReverbSettings {
public:
    ReverbSettings();

    void SetReflectionsDelay(u32 x);
    void SetReverbDelay(u8 x);
    void SetPositionLeft(u8 x);
    void SetPositionRight(u8 x);
    void SetMatrixLeft(u8 x);
    void SetMatrixRight(u8 x);
    void SetEarlyDiffusion(u8 x);
    void SetLateDiffusion(u8 x);
    void SetLowGain(u8 x);
    void SetLowCutoff(u8 x);
    void SetHighGain(u8 x);
    void SetHighCutoff(u8 x);
    void SetFilterFrequency(f32 x);
    void SetFilterMain(f32 x);
    void SetFilterHigh(f32 x);
    void SetReflectionsGain(f32 x);
    void SetReverbGain(f32 x);
    void SetDecayTime(f32 x);
    void SetDensity(f32 x);
    void SetRoomSize(f32 x);
    void SetDisablesLateField(bool x);
    void SetRoom(f32 x);
    void SetRoomHigh(f32 x);
    void SetRoomDecayTime(f32 x);
    void SetRoomDecayHigh(f32 x);
    void SetRoomReflections(f32 x);
    void SetRoomReflectionsDelay(f32 x);
    void SetRoomReverb(f32 x);
    void SetRoomReverbDelay(f32 x);
    void SetRoomDiffusion(f32 x);
    void SetRoomDensity(f32 x);
    void SetHighReference(f32 x);
    void SetEarlyPattern(s32 x);
    void SetEarlyPattern2(u32 x);
    void SetLatePattern(u32 x);
    void SetEarlyScaler(f32 x);
    void SetLateScaler(f32 x);
    void SetWetVolume(f32 x);
    void SetColoration(f32 x);
    void SetMix(f32 x);
    void SetTime(f32 x);
    void SetDamping(f32 x);
    void SetPreDelay(f32 x);

private:
    u8 m_unk0[0xE4];
};

inline void SetParams(ReverbSettings& settings, const AuxReverbParams& params)
{
    settings.SetReflectionsDelay(params.m_reflectionsDelay);
    settings.SetReverbDelay(params.m_reverbDelay);
    // This looks like a mistake of the game
    settings.SetReverbDelay(params.m_rearDelay);
    settings.SetPositionLeft(params.m_positionLeft);
    settings.SetPositionRight(params.m_positionRight);
    settings.SetMatrixLeft(params.m_matrixLeft);
    settings.SetMatrixRight(params.m_matrixRight);
    settings.SetEarlyDiffusion(params.m_earlyDiffusion);
    settings.SetLateDiffusion(params.m_lateDiffusion);
    settings.SetLowGain(params.m_lowGain);
    settings.SetLowCutoff(params.m_lowCutoff);
    settings.SetHighGain(params.m_highGain);
    settings.SetHighCutoff(params.m_highCutoff);
    settings.SetFilterFrequency(params.m_filterFrequency);
    settings.SetFilterMain(params.m_filterMain);
    settings.SetFilterHigh(params.m_filterHigh);
    settings.SetReflectionsGain(params.m_reflectionsGain);
    settings.SetReverbGain(params.m_reverbGain);
    settings.SetDecayTime(params.m_decayTime);
    settings.SetDensity(params.m_density);
    settings.SetRoomSize(params.m_roomSize);
    settings.SetDisablesLateField(params.m_disablesLateField != 0);
    settings.SetRoom(params.m_room);
    settings.SetRoomHigh(params.m_roomHigh);
    settings.SetRoomDecayTime(params.m_roomDecayTime);
    settings.SetRoomDecayHigh(params.m_roomDecayHigh);
    settings.SetRoomReflections(params.m_roomReflections);
    settings.SetRoomReflectionsDelay(params.m_roomReflectionsDelay);
    settings.SetRoomReverb(params.m_roomReverb);
    settings.SetRoomReverbDelay(params.m_roomReverbDelay);
    settings.SetRoomDiffusion(params.m_roomDiffusion);
    settings.SetRoomDensity(params.m_roomDensity);
    settings.SetHighReference(params.m_highReference);
    settings.SetEarlyPattern(params.m_earlyPattern);
    settings.SetEarlyPattern2(params.m_earlyPattern2);
    settings.SetLatePattern(params.m_latePattern);
    settings.SetEarlyScaler(params.m_earlyScaler);
    settings.SetLateScaler(params.m_lateScaler);
    settings.SetWetVolume(params.m_wetVolume);
    settings.SetColoration(params.m_coloration);
    settings.SetMix(params.m_mix);
    settings.SetTime(params.m_time);
    settings.SetDamping(params.m_damping);
    settings.SetPreDelay(params.m_preDelay);
}

}  // namespace engine

#endif  // ENGINE_REVERB_SETTINGS_H
