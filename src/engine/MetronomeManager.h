#ifndef ENGINE_METRONOME_MANAGER_H
#define ENGINE_METRONOME_MANAGER_H

#include "Metronome.h"
#include "Template.h"

namespace engine {

// The metronomes of the game. The first one is always there
class MetronomeManager {
public:
    MetronomeManager();
    ~MetronomeManager();

    void Stop(u32 i);
    bbool IsStopped(u32 i) const;
    void Start(u32 i);
    void Update(u32 i, f32 time);
    void SetTempo(u32 beatsPerMinute, u32 beatsPerBar, u32 beatUnit, u32 i);
    // That of the first one, if this one is stopped
    f32 GetPosition(bbool isOffsetInBeats, u32 i, f32 offset, f32 speed) const;

private:
    enum {
        c_count = 3
    };

    Metronome m_metronomes[c_count];
};

class MetronomeManager_Template : public SharedTemplate {
public:
    static const u32 c_id = 0xB33FDC7C;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return SharedTemplate::IsClassId(id);
    }

    MetronomeManager_Template() : m_beatsPerMinute(120) {}
    virtual ~MetronomeManager_Template() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void* Create() const { return NewObject<MetronomeManager_Template>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

private:
    u32 m_beatsPerMinute;
};

}  // namespace engine

#endif  // ENGINE_METRONOME_MANAGER_H
