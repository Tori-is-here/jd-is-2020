#ifndef ENGINE_SCENE_DATA_H
#define ENGINE_SCENE_DATA_H

#include "Beat.h"
#include "Map.h"
#include "StringId.h"
#include "ObjectFactory.h"
#include "Singleton.h"
#include "Vector.h"

namespace engine {

class BrickPlayer;
class BrickProvider;
class BrickProviderLibrary;
class EventListener;
class Playable;

struct PlayRange;
struct TapeTime;

class SceneId {
public:
    SceneId(u32 x) : m_id(x) {}
    SceneId(const SceneId& x) : m_id(x.m_id) {}

    bbool operator==(const SceneId& x) const { return m_id == x.m_id; }
    bbool operator<(const SceneId& x) const { return m_id < x.m_id; }

private:
    u32 m_id;
};

// Has data that belongs to a whole scene, one object of each class, and plays
// the two tapes of the game. The names are guesses
class SceneDataManager : public Singleton<SceneDataManager> {
public:
    struct Key {
        Key(const SceneId& scene, u32 classId) : m_scene(scene), m_classId(classId) {}
        Key(const Key& x) : m_scene(x.m_scene), m_classId(x.m_classId) {}

        bbool operator<(const Key& x) const
        {
            return m_scene < x.m_scene || (!(x.m_scene < m_scene) && m_classId < x.m_classId);
        }

        SceneId m_scene;
        StringId m_classId;
    };
    typedef Map<Key, const FactoryObject*> DataMap;

    SceneDataManager();
    virtual ~SceneDataManager();

    void Update();

    template <class T>
    void Add(SceneId scene, const T* data) NEVER_INLINE;
    template <class T>
    void Remove(SceneId scene) NEVER_INLINE;
    // NULL if the scene has no data of the class
    template <class T>
    const T* Get(SceneId scene);

    void SetChannelUser(SceneId scene, u32 channel, BrickProvider* user);
    void RemoveChannelUser(SceneId scene, u32 channel, BrickProvider* user);
    BrickProvider* GetChannelUser(SceneId scene, u32 channel);
    // For EventBrickProvider
    void AddListener(EventListener* listener);
    void RemoveListener(EventListener* listener);

    // Creates a playable and its brick
    template <class T>
    T* AddPlayable(u32 set, const PlayRange& range) NEVER_INLINE;
    void RemovePlayable(u32 set, Playable* playable);
    void RemovePlayables(u32 set, const Vector<Playable*>& playables);
    bbool IsReady(u32 set);
    void Start(u32 set);
    void Pause(u32 set);
    bbool IsStarted(u32 set) const;
    const TapeTime& GetTime(u32 set) const;
    // Of the tape, never less than 0
    TapeBeat GetTapeBeat(u32 set) const;
    Beat GetBeat(u32 set) const;
    f32 GetSeconds(u32 set) const;
    void Reset(u32 set);
    bbool IsPlaying(SceneId scene, bbool all);
    void Stop(SceneId scene);
    void Resume();
    void Suspend();
    bool IsSystemPaused() const;
    void Seek(u32 set, Beat beat);
    bbool HasBricks(u32 set) const;
    void UpdateSound();

private:
    enum { c_setCount = 2 };

    DataMap m_data;
    BrickProviderLibrary* m_library;
    BrickPlayer* m_players[c_setCount];
};

// Does nothing if the scene already has data of the class
template <class T>
void SceneDataManager::Add(SceneId scene, const T* data)
{
    Key key(scene, T::c_id);
    if (m_data.Find(key) == m_data.GetEnd())
        m_data.Insert(DataMap::Value(key, data));
}

template <class T>
void SceneDataManager::Remove(SceneId scene)
{
    m_data.erase(Key(scene, T::c_id));
}

template <class T>
const T* SceneDataManager::Get(SceneId scene)
{
    DataMap::Iterator i = m_data.Find(Key(scene, T::c_id));
    if (i != m_data.GetEnd())
        return static_cast<const T*>(i->m_second);
    return NULL;
}

}  // namespace engine

#endif  // ENGINE_SCENE_DATA_H
