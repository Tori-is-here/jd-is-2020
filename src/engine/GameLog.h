#ifndef ENGINE_GAME_LOG_H
#define ENGINE_GAME_LOG_H

#include "Path.h"
#include "Thread.h"

namespace engine {

class BufferedWriter;

// Writes what the game does to a file, for a tool on a computer
class GameLog {
public:
    static const u32 c_eventSize = 0x400;

    GameLog();
    ~GameLog();

    static GameLog* Get();
    String8 GetDefaultName() const;
    void Open(const char* name);
    void WriteDate();
    void WriteAllocator();
    void WriteModules();
    void WriteMessage(const char* text);
    void SetFrame(u32 frame);

    void Pause() { ++m_paused; }
    void Resume() { --m_paused; }

private:
    bool IsLogging() const
    {
        if (!m_open)
            return false;
        if (m_paused)
            return false;
        if (m_thread != c_noThread)
            return GetCurrentThread() == m_thread;
        return true;
    }

    bool m_open;
    BufferedWriter* m_writer;
    Path m_path;
    OSMutex m_mutex;
    u8 m_buffer[c_eventSize];
    u32 m_paused;
    u32 m_thread;  // only this one is written, if there is one
};

}  // namespace engine

#endif  // ENGINE_GAME_LOG_H
