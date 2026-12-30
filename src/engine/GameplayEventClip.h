#ifndef ENGINE_GAMEPLAY_EVENT_CLIP_H
#define ENGINE_GAMEPLAY_EVENT_CLIP_H

#include "Clip.h"
#include "String8.h"

namespace engine {

class GameplayEventClipPlayer : public ClipPlayerWithActor {
public:
    static const u32 c_id = 0x75EB3EFA;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipPlayerWithActor::IsClass(id);
    }
    virtual void* Create() const { return NewObject<GameplayEventClipPlayer>(); }

    GameplayEventClipPlayer() {}
    GameplayEventClipPlayer(Clip* clip) : ClipPlayerWithActor(clip) {}
    virtual ~GameplayEventClipPlayer() {}

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks) {}
    virtual void Start();
    virtual void Stop();
    virtual bbool IsSkipped() { return 1; }

private:
    void Notify(bbool isStart);
};

// Tells the listeners of the first tape player that something happens
class GameplayEventClip : public ClipWithActor {
public:
    static const u32 c_id = 0xCE73233E;

    enum Type {
        Type_Unk0 = 0,
        Type_Unk18 = 18,
        Type_Unk19 = 19
    };


    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipWithActor::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<GameplayEventClip>(); }

    GameplayEventClip() : m_type(Type_Unk0) {}
    virtual ~GameplayEventClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return GameplayEventClipPlayer::c_id; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    Type GetType() const { return m_type; }
    const String8& GetText() const { return m_text; }

private:
    Type m_type;
    String8 m_text;
};

}  // namespace engine

#endif  // ENGINE_GAMEPLAY_EVENT_CLIP_H
