#ifndef ENGINE_SCENE_DATA_H
#define ENGINE_SCENE_DATA_H

#include "Map.h"
#include "StringId.h"
#include "ObjectFactory.h"
#include "Singleton.h"

namespace engine {

class SceneChannelUser;

class SceneId {
public:
    SceneId(u32 x) : m_id(x) {}
    SceneId(const SceneId& x) : m_id(x.m_id) {}

    bbool operator==(const SceneId& x) const { return m_id == x.m_id; }
    bbool operator<(const SceneId& x) const { return m_id < x.m_id; }

private:
    u32 m_id;
};

// Data that belongs to a whole scene, one object of each class. The names are
// guesses
class SceneDataManager {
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

    template <class T>
    void Add(SceneId scene, const T* data) NEVER_INLINE;
    template <class T>
    void Remove(SceneId scene) NEVER_INLINE;
    // NULL if the scene has no data of the class
    template <class T>
    const T* Get(SceneId scene);

    void SetChannelUser(const u32& scene, u32 channel, SceneChannelUser* user);
    void RemoveChannelUser(const u32& scene, u32 channel, SceneChannelUser* user);
    SceneChannelUser* GetChannelUser(const u32& scene, u32 channel);

private:
    u32 m_unk0;
    DataMap m_data;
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
