#ifndef ENGINE_SYSTEM_ADAPTER_H
#define ENGINE_SYSTEM_ADAPTER_H

#include "Singleton.h"
#include "String8.h"

namespace engine {

class Path;
class View;
class Writer;

struct SystemTime {
    SystemTime() { FillMemory(this, 0, sizeof(*this)); }

    const char* GetMonthName() const;

    u32 m_second : 6;
    u32 m_minute : 6;
    u32 m_hour : 5;
    u32 m_day : 5;
    u32 m_month : 4;
    u32 m_unk0 : 6;
    u32 m_unk4 : 20;
    u32 m_year : 12;
};

class SystemAdapter {
public:
    typedef void (*ModuleFunction)(const char* name, u32 address, u32 size, Writer& writer);

    virtual void Unk08() = 0;
    virtual bbool Init() = 0;
    virtual bbool CreateMainWindow(u32 width, u32 height, u32 unk1, u32 unk2, u32 unk3, u32 fullscreen, u32 unk4, const String8& title, bbool waitVbl, const String8& shadersFolder, bbool visible) = 0;
    virtual void Unk14() {}
    virtual void Unk18() {}
    virtual void Unk1C(u32 unk) {}
    virtual bbool Unk20() { return 1; }
    virtual void Unk24() = 0;
    virtual void Unk28() = 0;
    virtual bbool Unk2C() = 0;  // whether the game is ending
    virtual void Unk30() = 0;
    virtual void Unk34() { m_unk24 = 1; }
    virtual void Unk38() = 0;
    virtual void Unk3C(s32 x, s32 y, u32 width, u32 height) {}
    virtual void Unk40() = 0;
    virtual void Unk44() {}
    virtual void Unk48() = 0;
    virtual f64 GetSeconds() = 0;
    virtual double GetFrameTime() { return 0.0; }
    virtual void Unk54() = 0;
    virtual void Unk58() = 0;
    virtual void Unk5C() = 0;
    virtual void Unk60() = 0;
    virtual void Unk64() = 0;
    virtual void Unk68() = 0;
    virtual void Unk6C() = 0;
    virtual bbool HasStorage() = 0;
    virtual Path GetStorage() = 0;
    virtual bbool HasOtherStorage() = 0;
    virtual Path GetOtherStorage() = 0;
    virtual void Unk80() = 0;
    virtual void Unk84() = 0;
    virtual void Unk88() = 0;
    virtual void Unk8C() = 0;
    virtual void Unk90() = 0;
    virtual void Unk94() = 0;
    virtual void Unk98() = 0;
    virtual void Unk9C() = 0;
    virtual void UnkA0() = 0;
    virtual void UnkA4() = 0;
    virtual void GetTime(SystemTime& time) {}
    virtual void UnkAC() = 0;
    virtual void UnkB0() = 0;
    virtual void UnkB4() = 0;
    virtual void GetTicks(u64& ticks) = 0;
    virtual void GetDate(u64& date) = 0;
    virtual void UnkC0() {}
    virtual void UnkC4() = 0;
    virtual void UnkC8() = 0;
    virtual void UnkCC() = 0;
    virtual void UnkD0() = 0;
    virtual bbool ShowMessage(const String8& title, const String8& text, u32 buttons, u32 icon, u32 unk) = 0;
    virtual void UnkD8() = 0;
    virtual void UnkDC() = 0;
    virtual void UnkE0() = 0;
    virtual void UnkE4() = 0;
    virtual void UnkE8() = 0;
    virtual void UnkEC() = 0;
    virtual void UnkF0() = 0;
    virtual void UnkF4() = 0;
    virtual void UnkF8() = 0;
    virtual void ForEachModule(ModuleFunction function, Writer& writer) = 0;

    void SetUnkC(bbool x) { m_unkC = x; }
    void SetSilent(bbool x) { m_silent = x; }
    void AddView(View* view);
    bbool Unk6161F4();

    u8 m_unk4[8];
    bbool m_unkC;
    u8 m_unk10[0x14];
    bbool m_unk24;
    u8 m_unk28[8];
    bbool m_silent;
};

inline SystemAdapter* GetSystem() ALWAYS_INLINE;
inline SystemAdapter* GetSystem() { return Singleton<SystemAdapter>::s_instance; }

}  // namespace engine

#endif  // ENGINE_SYSTEM_ADAPTER_H
