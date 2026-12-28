#ifndef ENGINE_GAME_LOG_H
#define ENGINE_GAME_LOG_H

#include "String8.h"

namespace engine {

class GameLog {
public:
    static GameLog* Get();
    String8 GetDefaultName() const;
    void Open(const char* name);
    void SetFrame(u32 frame);

    void Pause() { ++m_paused; }
    void Resume() { --m_paused; }

private:
    u8 m_unk0[0x438];
    u32 m_paused;
};

}  // namespace engine

#endif  // ENGINE_GAME_LOG_H
