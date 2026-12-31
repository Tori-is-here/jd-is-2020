#ifndef ENGINE_SOUND_PLAYER_H
#define ENGINE_SOUND_PLAYER_H

#include "Atomic.h"
#include "SoundStream.h"
#include "StreamVoice.h"
#include "StringId.h"
#include "Vector.h"

namespace engine {

class SoundConfig_Template;

// Plays a stream that the game makes itself, such as the sound of a video. The
// names are guesses
class SoundPlayer {
public:
    // Is told when the voice needs more
    class Listener {
    public:
        virtual ~Listener() {}
        virtual void Unk0C() = 0;
    };

    SoundPlayer(StringId name, u32 channelCount);
    virtual ~SoundPlayer();
    // Called by the thread of the sound
    virtual void SetPosition(u64 frame);

    void Open(SoundStream* stream, StringId bus);
    void Close();
    void Start();
    void Stop();
    void Update(f32 seconds);
    void Pause();
    void Resume();

    StringId GetName() const { return m_name; }

private:
    struct Position {
        Position(u32 frame) : m_frame(frame), m_time(GetSoundTime()) {}
        Position(u32 frame, f32 time) : m_frame(frame), m_time(time) {}

        u32 m_frame;
        f32 m_time;
    };

    Voice* GetVoice() { return &m_voice; }

    Publisher<Position> m_position;
    StringId m_name;
    u32 m_channelCount;
    GeneratedVoice m_voice;
    u32 m_frame;
    Listener* m_listener;
    bool m_isPaused;
    StringId m_bus;
};

class SoundPlayers {
public:
    SoundPlayers();
    virtual ~SoundPlayers();

    void Init(const SoundConfig_Template& config);
    void Update(f32 seconds);
    void Pause();
    void Resume();
    // The one with this name, or NULL
    SoundPlayer* Find(StringId name);

private:
    Vector<SoundPlayer*> m_players;
};

}  // namespace engine

#endif  // ENGINE_SOUND_PLAYER_H
