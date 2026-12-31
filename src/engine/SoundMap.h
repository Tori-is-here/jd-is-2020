#ifndef ENGINE_SOUND_MAP_H
#define ENGINE_SOUND_MAP_H

#include "SmallVector.h"
#include "SoundHandle.h"
#include "Vector.h"

namespace engine {

// The sounds that are played, without an order. The name is a guess
template <class T>
class SoundMap {
public:
    u32 size() const { return m_values.size(); }
    T& operator[](u32 i) { return m_values[i]; }

    void Add(const SoundHandle& key, const T& value)
    {
        u32 id = key.Get();
        m_keys.Add(id);
        m_values.push_back(value);
    }

    void Remove(const SoundHandle& key)
    {
        s32 i = m_keys.Find(key.Get());
        if (i >= 0)
        {
            m_keys.RemoveAt(i);
            *(m_values.begin() + i) = m_values.back();
            m_values.pop_back();
        }
    }

    // The value of the key, or NULL
    T Find(const SoundHandle& key)
    {
        s32 i = m_keys.Find(key.Get());
        return i != -1 ? m_values[i] : NULL;
    }

private:
    SmallVector<u32, 1, 5> m_keys;
    Vector<T> m_values;
};

}  // namespace engine

#endif  // ENGINE_SOUND_MAP_H
