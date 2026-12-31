#ifndef ENGINE_TEXT_CLIP_H
#define ENGINE_TEXT_CLIP_H

#include "Clip.h"

namespace engine {

class TextClipPlayer : public ClipPlayerWithActor {
public:
    static const u32 c_id = 0x033E71D7;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipPlayerWithActor::IsClass(id);
    }
    virtual void* Create() const { return NewObject<TextClipPlayer>(); }

    TextClipPlayer() {}
    TextClipPlayer(Clip* clip) : ClipPlayerWithActor(clip) {}
    virtual ~TextClipPlayer() {}

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks) {}
    virtual void Prepare();
    virtual void Start();
    virtual void OnSeek();

private:
    // Does nothing in this version
    void Unk() NEVER_INLINE {}
};

// Sets the text of actors
class TextClip : public ClipWithActor {
public:
    static const u32 c_id = 0xE5B334C8;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipWithActor::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<TextClip>(); }

    TextClip() : m_text(0) {}
    virtual ~TextClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return TextClipPlayer::c_id; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    u32 GetText() const { return m_text; }

private:
    u32 m_text;  // the id of its translations
};

}  // namespace engine

#endif  // ENGINE_TEXT_CLIP_H
