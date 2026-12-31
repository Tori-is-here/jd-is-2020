#ifndef ENGINE_MUSIC_MANAGER_H
#define ENGINE_MUSIC_MANAGER_H

#include "GameEvent.h"
#include "MusicInstance.h"
#include "SoundMap.h"
#include "TemplateList.h"

namespace engine {

// Plays the music of the scenes. Its name is in the game, those of its functions
// are guesses
class MusicManager : public EventListener {
public:
    MusicManager();
    virtual ~MusicManager();
    virtual void ReceiveEvent(GameEvent* event);
    virtual String8 GetListenerName() { return "MusicManager"; }

    // Does nothing in this version of the game
    void Init() NEVER_INLINE;
    void Update(f32 seconds);
    void Stop(u32 music, f32 fadeTime, bbool isOnNext);
    void StopAll(f32 fadeTime);
    void SetVolume(u32 music, f32 volume);
    // Plays a sound with the music
    bbool PlaySound(SoundHandle sound, u32 music, f32 volume, bbool unk);
    Music* GetMusic(u32 id);
    // The one with this handle, or NULL
    MusicInstance* FindInstance(const SoundHandle& handle) { return m_playing.Find(handle); }
    void AddMusic(Music* music);
    void RemoveMusic(Music* music);

private:
    enum {
        c_count = 3
    };

    void DeleteMusics();
    // Makes an instance ready to be played, or gives NULL
    MusicInstance* Open(Music* music, f32 unk, StringId bus);
    void Free(MusicInstance* instance);
    void Play(u32 music, StringId part, f32 fadeInTime, f32 fadeOutTime, u32 unk, bbool unk2, f32 volume, StringId bus, f32 unk3, f32 delay);
    void SetInput(StringId name, u32 value);
    // The one with this music that isn't replaced by another, or NULL
    MusicInstance* FindPlaying(u32 music)
    {
        for (u32 i = 0; i < m_playing.size(); ++i)
        {
            MusicInstance* instance = m_playing[i];
            if (!instance->m_transitionChild && music == instance->m_id && instance->IsPlaying())
                return instance;
        }
        return NULL;
    }

    TemplateList m_templates;
    SoundMap<MusicInstance*> m_playing;
    Vector<MusicInstance*> m_free;
    Music* m_musics[c_count];
    // Played when their music is added
    EventPlayMusic m_waiting[c_count];
};

inline void MusicManager::Init() {}

}  // namespace engine

#endif  // ENGINE_MUSIC_MANAGER_H
