#ifndef ENGINE_PLEO_COMPONENT_H
#define ENGINE_PLEO_COMPONENT_H

#include "ActorComponent.h"
#include "TextureReference.h"
#include "VideoPlayer.h"

namespace engine {

class PleoComponent_Template;

// Plays a video
class PleoComponent : public ActorComponent {
public:
    static const u32 c_id = 0x1263DAD9;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == ActorComponent::c_id;
    }

    PleoComponent();
    virtual ~PleoComponent();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) PleoComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 1; }
    virtual bbool NeedsDraw() const { return 0; }
    virtual void Update(f32 time);
    virtual void Load(u32 mode);
    virtual void Start();
    virtual void Stop();
    virtual void Unload();
    virtual void Unk88();
    virtual void Unk8C();
    virtual bbool IsAtEnd() const;

    bbool IsOpen() const { return m_state != State_Closed; }
    void Open(f64 start, f64 end);
    bbool IsReady() const;
    void Play();
    void StopPlaying();
    void Close();
    bbool IsClosed() const;
    const VideoInfo& GetInfo() const;

private:
    enum State {
        State_Closed,
        State_Opening,
        State_Ready,
        State_Playing,
        State_Closing
    };

    const PleoComponent_Template* GetTemplate() const
    {
        return reinterpret_cast<const PleoComponent_Template*>(m_template);
    }
    bbool CanOpen() const;
    void UpdateInfo();

    VideoClock* m_clock;
    bbool m_isPlayWanted;  // as soon as it is possible
    // Those that aren't empty are used instead of the ones of the template
    Path m_path;
    VideoName m_audio;
    String8 m_channel;
    u32 m_scene;
    TextureReference m_file;
    VideoPlayer m_player;
    State m_state;
    VideoInfo m_info;
};

class PleoComponent_Template : public ActorComponentTemplate {
public:
    static const u32 c_id = 0x9A0A4843;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return ActorComponentTemplate::IsClassId(id);
    }

    PleoComponent_Template() :
        m_playsAtStart(1), m_unk38(0), m_unk3C(0), m_unk40(1), m_loops(0), m_unk48(1), m_unk4C(0), m_sendsEnd(1), m_channel("MainChannel"),
        m_type("VIDEO")
    {
    }

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) PleoComponent_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) PleoComponent; }
    virtual u32 GetComponentId() const { return PleoComponent::c_id; }
    virtual ~PleoComponent_Template() {}

    const Path& GetFilePath() const { return m_filePath; }

    Path m_path;
    String8 m_audio;
    bbool m_playsAtStart;
    s32 m_unk38;
    s32 m_unk3C;
    s32 m_unk40;
    bbool m_loops;
    s32 m_unk48;
    s32 m_unk4C;
    bbool m_sendsEnd;  // an event
    String8 m_channel;
    Path m_filePath;  // of a video that is loaded with the actor
    StringId m_type;
};

}  // namespace engine

#endif  // ENGINE_PLEO_COMPONENT_H
