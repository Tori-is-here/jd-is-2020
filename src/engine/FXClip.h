#ifndef ENGINE_FX_CLIP_H
#define ENGINE_FX_CLIP_H

#include "Clip.h"
#include "StringId.h"

namespace engine {

class FXControllerComponent;
class FxBankComponent;

class FXBaseClipPlayer : public ClipPlayerWithActor {
public:
    static const u32 c_id = 0x34E22FCC;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipPlayerWithActor::IsClass(id);
    }

    FXBaseClipPlayer() {}
    FXBaseClipPlayer(Clip* clip) : ClipPlayerWithActor(clip) {}
    virtual ~FXBaseClipPlayer() {}

    virtual bbool IsSkipped() { return 1; }

protected:
    struct Event {
        enum Type {
            Type_Start = 0,
            Type_Stop = 1,
            Type_Seek = 2
        };

        Event(Type type, const StringId& name)
        {
            m_type = type;
            m_name = name;
        }

        Type m_type;
        StringId m_name;
    };

    virtual void OnEvent(FXControllerComponent* controller, const Event& event) {}
    // Not known, no class has its own
    virtual void Unk88() {}

    void SendEvent(const Event& event);
    FxBankComponent* GetBank(Actor* actor) const;
};

// Starts effects of actors
class FXBaseClip : public ClipWithActor {
public:
    static const u32 c_id = 0xDD37AF9E;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipWithActor::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<FXBaseClip>(); }

    FXBaseClip();
    virtual ~FXBaseClip() {}

    void SerializeMembers(Serializer& serializer, u32 flags);

    const StringId& GetName() const { return m_name; }

protected:
    StringId m_name;
};

class FXClipPlayer : public FXBaseClipPlayer {
public:
    static const u32 c_id = 0xE7AA1DD1;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return FXBaseClipPlayer::IsClass(id);
    }
    virtual void* Create() const { return NewObject<FXClipPlayer>(); }

    FXClipPlayer() NEVER_INLINE {}
    FXClipPlayer(Clip* clip) : FXBaseClipPlayer(clip) {}
    virtual ~FXClipPlayer() {}

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks) {}
    virtual void Start();
    virtual void Stop();
    virtual void OnSeek();

    bbool HasEffect() const;

protected:
    virtual void OnEvent(FXControllerComponent* controller, const Event& event);
};

// Starts an effect and stops it at the end
class FXClip : public FXBaseClip {
public:
    static const u32 c_id = 0x0F19B038;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return FXBaseClip::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) FXClip; }

    FXClip();
    virtual ~FXClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return FXClipPlayer::c_id; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    bbool StopsAtOnce() const { return m_stopsAtOnce; }

private:
    bbool m_stopsAtOnce;
};

}  // namespace engine

#endif  // ENGINE_FX_CLIP_H
