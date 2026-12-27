#ifndef HOMEBUTTON_AX_SOUND_H
#define HOMEBUTTON_AX_SOUND_H

#include <revolution/types.h>

namespace homebutton {
    void PlaySeq(int id);
    void InitAxSound(const void* soundData, void* memBuf, u32 memSize);
    void ShutdownAxSound();
    void AxSoundMain();
    void StopAllSeq();
    void SetVolumeAllSeq(f32 volume);
    void SetSoundMode(u32 mode);
}  // namespace homebutton

#endif
