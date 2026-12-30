#ifndef ENGINE_MARKER_CLIP_H
#define ENGINE_MARKER_CLIP_H

#include "Clip.h"
#include "String8.h"

namespace engine {

class MarkerClipPlayer : public ClipPlayer {
public:
    static const u32 c_id = 0x87FAA6A8;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipPlayer::IsClass(id);
    }
    virtual void* Create() const { return new (MemoryId_Serializer) MarkerClipPlayer; }

    MarkerClipPlayer() {}
    MarkerClipPlayer(Clip* clip) : ClipPlayer(clip) {}
    virtual ~MarkerClipPlayer() {}

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks) {}
};

// Marks a place in a tape
class MarkerClip : public Clip {
public:
    static const u32 c_id = 0x5C944B01;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Clip::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) MarkerClip; }

    MarkerClip() {}
    virtual ~MarkerClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return MarkerClipPlayer::c_id; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    const String8& GetName() const { return m_name; }

private:
    String8 m_name;
};

}  // namespace engine

#endif  // ENGINE_MARKER_CLIP_H
