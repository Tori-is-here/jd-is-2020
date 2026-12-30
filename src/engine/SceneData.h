#ifndef ENGINE_SCENE_DATA_H
#define ENGINE_SCENE_DATA_H

#include "Map.h"
#include "StringId.h"
#include "ObjectFactory.h"
#include "Singleton.h"

namespace engine {

class SceneChannelUser;

// Data that belongs to a whole scene, one object of each class. The names are
// guesses
class SceneDataManager {
public:
    struct SceneId {
        SceneId(u32 x) : m_id(x) {}
        SceneId(const SceneId& x) : m_id(x.m_id) {}
        bbool operator<(const SceneId& x) const { return m_id < x.m_id; }

        u32 m_id;
    };
    struct Key {
        Key(u32 scene, u32 classId) : m_scene(scene), m_classId(classId) {}
        Key(const Key& x) : m_scene(x.m_scene), m_classId(x.m_classId) {}

        bbool operator<(const Key& x) const
        {
            bbool less = 0;
            if (m_scene < x.m_scene || (!(x.m_scene < m_scene) && m_classId < x.m_classId))
                less = 1;
            return less;
        }

        SceneId m_scene;
        StringId m_classId;
    };
    typedef Map<Key, const FactoryObject*> DataMap;

    template <class T>
    void Add(const u32& scene, const T* data) NEVER_INLINE;
    template <class T>
    void Remove(const u32& scene) NEVER_INLINE;

    void SetChannelUser(const u32& scene, u32 channel, SceneChannelUser* user);
    void RemoveChannelUser(const u32& scene, u32 channel, SceneChannelUser* user);
    SceneChannelUser* GetChannelUser(const u32& scene, u32 channel);

private:
    u32 m_unk0;
    DataMap m_data;
};

// Does nothing if the scene already has data of the class
template <class T>
void SceneDataManager::Add(const u32& scene, const T* data)
{
    Key key(scene, T::c_id);
    if (m_data.Find(key) == m_data.GetEnd())
        m_data.Insert(DataMap::Value(key, data));
}

template <class T>
void SceneDataManager::Remove(const u32& scene)
{
    m_data.erase(Key(scene, T::c_id));
}

}  // namespace engine

#endif  // ENGINE_SCENE_DATA_H
