#ifndef ENGINE_CLIP_PLAYER_POOL_H
#define ENGINE_CLIP_PLAYER_POOL_H

#include <list>

#include "Clip.h"
#include "Map.h"
#include "ObjectFactory.h"
#include "StdAllocator.h"

namespace engine {

// Keeps players that aren't used now, so that they don't have to be made again.
// Only for some of the classes. The name is a guess
class ClipPlayerPool {
public:
    ClipPlayerPool();

    void Init();

    // Whether it has players of the class
    bbool HasClass(u32 id) const;
    ClipPlayer* Take(Clip* clip, TapePlayer* player, ClipPlayer* parent);
    // Returns whether it was taken from here
    bbool Return(ClipPlayer* player);

    static ClipPlayerPool& Get()
    {
        static ClipPlayerPool s_pool;
        return s_pool;
    }

private:
    typedef std::list<ClipPlayer*, StdAllocator> Players;

    // A number that starts at 0
    template <class T>
    struct Number {
        Number(const T& value = T()) : m_value(value) {}

        T m_value;
    };
    typedef Number<u32> Count;

    void RegisterClasses();
    template <class T>
    void AddClass();
    void Fill(u32 id, u32 count);
    void Shrink(u32 id, u32 count);

    ObjectFactory m_factory;
    Map<u32, Players> m_players;  // those that aren't used
    Map<u32, Count> m_counts;     // of all that were made
    bool m_canFill;
    bool m_canShrink;
    u32 m_size;  // how many players are made at once
};

}  // namespace engine

#endif  // ENGINE_CLIP_PLAYER_POOL_H
