#ifndef ENGINE_ENGINE_PARTS_H
#define ENGINE_ENGINE_PARTS_H

#include "FileListLoader.h"
#include "GameEvent.h"
#include "Map.h"
#include "Path.h"
#include "Singleton.h"
#include "String8.h"
#include "Vector.h"

namespace engine {

class ApplicationFramework;
class Service18;
class Service24;
class Service28;
class Service34;
class ServiceC;
class View;

// Parts of the engine that Engine.cpp deletes itself. Their order is the
// order of the virtual function tables in the game
class SavegameAdapter {
public:
    virtual ~SavegameAdapter()
    {
        if (m_entries.size())
        {
            for (u32 i = 0; i < 1; ++i)
            {
                if (m_entries[i].m_data)
                {
                    Free(m_entries[i].m_data);
                    m_entries[i].m_data = NULL;
                }
            }
        }
    }
    virtual void Init()
    {
        m_entries.resize(1);
        m_unk24 = 1;
    }
    virtual void Unk10() = 0;
    virtual void Unk14() = 0;
    virtual void Unk18() = 0;
    virtual void Unk1C() = 0;
    virtual void Unk20() = 0;
    virtual void Unk24() = 0;
    virtual void Unk28() = 0;
    virtual void Unk2C() = 0;
    virtual void Unk30() = 0;
    virtual void Unk34() = 0;
    virtual void Update() = 0;
    virtual void Unk3C() {}
    virtual bbool Unk40() { return 0; }
    virtual void SetUnk44(bbool x) { m_unk44 = x; }
    virtual void Unk48() {}
    virtual void SetUnk30(const u32& x, u32 unk)
    {
        m_unk30[0] = x;
        m_unk30[1] = unk;
    }
    virtual bbool Unk50() { return 1; }
    virtual bbool Unk54() { return IsEnabled(); }
    virtual u64 GetSize(u32 unk) = 0;
    virtual bbool Unk5C(u32 i, u32 unk) { return !(GetSize(unk) < m_unk30[i]); }
    virtual void Unk60() {}
    virtual void Unk64() {}
    virtual bbool Unk68() { return 0; }
    virtual bbool Unk6C() { return 0; }
    virtual bbool Unk70() { return 0; }
    virtual bbool Unk74() { return 1; }
    virtual void Unk78() = 0;
    virtual bbool IsEnabled();

    void SetUnk28(bbool x) { m_unk28 = x; }

private:
    struct Entry {
        Entry();

        u32 m_unk0;
        u32 m_unk4;
        String8 m_name;
        String8 m_value;
        void* m_data;
        u32 m_unk24;
        u32 m_unk28;
    };

    Vector<Entry> m_entries;
    u8 m_unk10[0x14];
    bbool m_unk24;
    bbool m_unk28;
    u8 m_unk2C[4];
    u32 m_unk30[2];
    Vector<u32> m_unk38;
    bbool m_unk44;
    u32 m_unk48;
    bbool m_unk4C;
};

// The strings' constructor is called here, not inlined
#pragma push
#pragma dont_inline on
inline SavegameAdapter::Entry::Entry() : m_unk0(0), m_unk4(0), m_data(0), m_unk24(0), m_unk28(0) {}
#pragma pop

class GestureListener {
public:
    virtual void Unk08() = 0;
};

// Finds the movements that players make
class GestureAdapter : public Singleton<GestureAdapter>, public GestureListener {
public:
    virtual ~GestureAdapter() {}

    void Init();
    void Shutdown();
    void Update();

private:
    struct Player {
        u8 m_unk0[0x18];
        Vector<u32> m_unk18;
        u8 m_unk24[0x18];
    };

    f32 m_unk8[4];
    Player m_players[4];
};

class MicAdapter : public Singleton<MicAdapter> {
public:
    virtual ~MicAdapter() {}
    virtual void Unk0C() = 0;
    virtual void Update() = 0;
    virtual void Unk14() = 0;
    virtual void Unk18() = 0;
    virtual void Unk1C() = 0;
    virtual void Unk20() = 0;
    virtual void Unk24() = 0;
    virtual void Unk28() = 0;
    virtual void Unk2C() = 0;
    virtual void Unk30() = 0;
    virtual void Unk34() = 0;
};

class KinectAdapter : public Singleton<KinectAdapter> {
public:
    virtual ~KinectAdapter() {}
    virtual void Init() = 0;
    virtual void Unk10() = 0;
    virtual void Shutdown() = 0;
    virtual void Update(bbool unk) = 0;
};

class VideoFeedAdapter : public Singleton<VideoFeedAdapter> {
public:
    virtual ~VideoFeedAdapter() {}
    virtual void Init() = 0;
    virtual void Shutdown() = 0;
    virtual void Update() = 0;
};

class OnlineAdapter : public Singleton<OnlineAdapter> {
public:
    virtual ~OnlineAdapter() {}

    Service24* GetUnk2C() { return m_unk2C; }
    Service24* GetUnk28() { return m_unk28; }
    Service34* GetUnk4() { return m_unk4; }
    Service28* GetUnk30() { return m_unk30; }
    ServiceC* GetUnkC() { return m_unkC; }
    Service18* GetUnk10();

    Service34* m_unk4;
    u8 m_unk8[4];
    ServiceC* m_unkC;
    Service18* m_unk10;
    u8 m_unk14[0x14];
    Service24* m_unk28;
    Service24* m_unk2C;
    Service28* m_unk30;
};

class Object68 : public Singleton<Object68> {
public:
    virtual ~Object68() {}
};

class Object2E8 : public Singleton<Object2E8> {
public:
    virtual ~Object2E8() {}

    void Unk2F80D8();
    void Shutdown(bbool unk);

private:
    struct Unk4 {
        Unk4();
        ~Unk4();
        u8 m_unk0[0xB4];
    };
    struct UnkB8 {
        UnkB8();
        ~UnkB8();
        u8 m_unk0[0x68];
    };
    struct Unk120 {
        Unk120();
        ~Unk120();
        u8 m_unk0[0x64];
    };
    // Only holds the object
    template <class T>
    struct Holder {
        T m_object;
    };

    Unk4 m_unk4;
    Holder<UnkB8> m_unkB8;
    Holder<Unk120> m_unk120;
};

// Sends the events that everyone can listen to
class EventManager : public EventSender {
public:
    EventManager() : EventSender("EventManager", 1) {}
};

class Object88 : public FileListLoader {
public:
    virtual ~Object88() {}
};

class Object300 : public Singleton<Object300> {
public:
    struct Value {
        Path m_path;
        s32 m_unk18;
    };

    // Finds the files that belong to names
    class Paths {
    public:
        Path& Find(const String8& name);

    private:
        Map<String8, Value> m_values;
    };

    virtual ~Object300() {}

    void Init();

    Paths m_paths;
    Path m_path;
};

class ObjectF0 : public Singleton<ObjectF0> {
public:
    virtual ~ObjectF0() {}

private:
    struct Value;

    Map<u32, Value*> m_unk4;
};

class ObjectF4 : public Singleton<ObjectF4> {
public:
    virtual ~ObjectF4() {}

    void Init();
    Path Unk241AA4(const Path& path);

private:
    struct Entry {
        String8 m_unk0;
        String8 m_unkC;
        String8 m_unk18;
        String8 m_unk24;
    };

    Vector<Entry> m_entries;
    Vector<String8> m_unk10;
};

}  // namespace engine

#endif  // ENGINE_ENGINE_PARTS_H
