#ifndef ENGINE_AUX_REVERB_PARAMS_H
#define ENGINE_AUX_REVERB_PARAMS_H

#include "StringId.h"

namespace engine {

class Serializer;

// How rooms echo. The names are guesses. The first two parts have the same
// members as the parameters of the reverbs of other consoles, in that order
struct AuxReverbParams {
    static const char* GetTypeName() { return NULL; }

    AuxReverbParams()
        : m_reflectionsDelay(0), m_reverbDelay(0), m_rearDelay(0), m_positionLeft(0), m_positionRight(0),
          m_matrixLeft(0), m_matrixRight(0), m_earlyDiffusion(0), m_lateDiffusion(0), m_lowGain(0),
          m_lowCutoff(0), m_highGain(0), m_highCutoff(0), m_filterFrequency(20.0f), m_filterMain(0.0f),
          m_filterHigh(0.0f), m_reflectionsGain(0.0f), m_reverbGain(0.0f), m_decayTime(0.1f), m_density(0.0f),
          m_roomSize(1.0f), m_disablesLateField(1), m_room(0.0f), m_roomHigh(0.0f), m_roomDecayTime(0.1f),
          m_roomDecayHigh(0.1f), m_roomReflections(0.0f), m_roomReflectionsDelay(0.0f), m_roomReverb(0.0f),
          m_roomReverbDelay(0.0f), m_roomDiffusion(0.0f), m_roomDensity(0.0f), m_highReference(20.0f),
          m_earlyPattern(-1), m_earlyPattern2(0), m_latePattern(0), m_earlyScaler(0.0f), m_lateScaler(20.0f),
          m_wetVolume(0.0f), m_coloration(0.0f), m_mix(0.0f), m_time(0.0f), m_damping(0.0f), m_preDelay(0.0f)
    {
    }

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    // The parameters of one console's reverb
    u32 m_reflectionsDelay;
    u8 m_reverbDelay;
    u8 m_rearDelay;
    u8 m_positionLeft;
    u8 m_positionRight;
    u8 m_matrixLeft;
    u8 m_matrixRight;
    u8 m_earlyDiffusion;
    u8 m_lateDiffusion;
    u8 m_lowGain;
    u8 m_lowCutoff;
    u8 m_highGain;
    u8 m_highCutoff;
    f32 m_filterFrequency;
    f32 m_filterMain;
    f32 m_filterHigh;
    f32 m_reflectionsGain;
    f32 m_reverbGain;
    f32 m_decayTime;
    f32 m_density;
    f32 m_roomSize;
    bbool m_disablesLateField;

    // Those of another one
    f32 m_room;
    f32 m_roomHigh;
    f32 m_roomDecayTime;
    f32 m_roomDecayHigh;
    f32 m_roomReflections;
    f32 m_roomReflectionsDelay;
    f32 m_roomReverb;
    f32 m_roomReverbDelay;
    f32 m_roomDiffusion;
    f32 m_roomDensity;
    f32 m_highReference;
    s32 m_earlyPattern;
    u32 m_earlyPattern2;
    u32 m_latePattern;
    f32 m_earlyScaler;
    f32 m_lateScaler;
    f32 m_wetVolume;

    // Those of the Wii
    f32 m_coloration;
    f32 m_mix;
    f32 m_time;
    f32 m_damping;
    f32 m_preDelay;
};

}  // namespace engine

#endif  // ENGINE_AUX_REVERB_PARAMS_H
