#ifndef ENGINE_SPAWN_INFO_H
#define ENGINE_SPAWN_INFO_H

#include "ObjectReference.h"
#include "Path.h"
#include "String8.h"
#include "Vec.h"

namespace engine {

// What an actor is made from. All names are guesses
struct SpawnInfo {
    String8 m_name;
    Vec3 m_position;
    f32 m_angle;
    u32 m_unk1C;
    Path m_path;
    Path m_unk38;
    void* m_unk50;
    ObjectReference m_scene;
    u32 m_unk58;
    u8 m_unk5C[0x18];
    u32 m_unk74_0 : 1;
    u32 m_unk74_1 : 1;
    u32 m_unk74_2 : 1;
    u32 m_unk74_3 : 1;
    u32 m_unk74_4 : 1;
    ObjectReference m_parent;
    u32 m_unk7C;
    u32 m_referenceCount;
};

// Makes an info, and deletes it with the last reference to it
class SpawnInfoReference {
public:
    SpawnInfoReference();
    ~SpawnInfoReference();

    SpawnInfo* Get() const { return m_info; }

private:
    SpawnInfo* m_info;
};

}  // namespace engine

#endif  // ENGINE_SPAWN_INFO_H
