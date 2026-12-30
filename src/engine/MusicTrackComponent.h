#ifndef ENGINE_MUSIC_TRACK_COMPONENT_H
#define ENGINE_MUSIC_TRACK_COMPONENT_H

#include "ActorComponent.h"
#include "MusicTrackData.h"

namespace engine {

class MusicTrackComponent_Template;

// Gives the scene of its actor the data of a song's music
class MusicTrackComponent : public ActorComponent {
public:
    static const u32 c_id = 0x7A7C235B;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == ActorComponent::c_id;
    }

    MusicTrackComponent() : m_scene(0) {}
    virtual ~MusicTrackComponent() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) MusicTrackComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 0; }
    virtual bbool NeedsDraw() const { return 0; }
    virtual void Start();
    virtual void Stop();
    virtual String8 GetListenerName() { return "MusicTrackComponent"; }

private:
    const MusicTrackComponent_Template* GetTemplate() const
    {
        return reinterpret_cast<const MusicTrackComponent_Template*>(m_template);
    }

    u32 m_scene;
};

class MusicTrackComponent_Template : public ActorComponentTemplate {
public:
    static const u32 c_id = 0x02883A7E;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return ActorComponentTemplate::IsClassId(id);
    }

    MusicTrackComponent_Template();
    virtual ~MusicTrackComponent_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) MusicTrackComponent_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) MusicTrackComponent; }
    virtual u32 GetComponentId() const { return MusicTrackComponent::c_id; }

    const MusicTrackData* GetData() const { return &m_data; }

private:
    MusicTrackData m_data;
};

}  // namespace engine

#endif  // ENGINE_MUSIC_TRACK_COMPONENT_H
