#ifndef ENGINE_MOVE_GESTURE_RESOURCE_H
#define ENGINE_MOVE_GESTURE_RESOURCE_H

#include "Resource.h"

namespace engine {

// The bytes of a file as they are. The names are guesses
class MoveGestureResource : public Resource {
public:
    static const u32 c_id = 0xF52606E0;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == 0x3205E118;
    }

    MoveGestureResource(const Path& path);
    virtual ~MoveGestureResource();

    virtual bbool Load();
    virtual void UnloadData() {}
    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual u32 GetType() { return ResourceType_MoveGesture; }

private:
    void* m_data;
    u32 m_size;
    u32 m_unk5C;
};

}  // namespace engine

#endif  // ENGINE_MOVE_GESTURE_RESOURCE_H
