#ifndef ENGINE_SYSTEM_ADAPTER_H
#define ENGINE_SYSTEM_ADAPTER_H

#include "Path.h"
#include "Singleton.h"
#include "SmallVector.h"

namespace engine {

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

// The languages of the game's text
enum Language {
    Language_English,
    Language_French,
    Language_Japanese,
    Language_German,
    Language_Spanish,
    Language_Italian,
    Language_Korean,
    Language_TraditionalChinese,
    Language_Portuguese,
    Language_SimplifiedChinese,
    Language_Polish,
    Language_Russian,
    Language_Dutch,
    Language_Danish,
    Language_Norwegian,
    Language_Swedish,
    Language_Finnish,
    Language_DevReference = 18
};

s32 ChooseLanguage(s32 language, const s32* languages, u32 count, s32 other);
void GetLanguageName(s32 language, String8& name);

// What the game needs from the system it runs on. Each system has its own
// class for it
class SystemAdapter : public Singleton<SystemAdapter> {
public:
    typedef void (*ModuleFunction)(const char* name, u32 address, u32 size, Writer& writer);

    SystemAdapter();
    virtual ~SystemAdapter() {}

    virtual bbool Init() { return 0; }
    virtual bbool CreateMainWindow(u32 width, u32 height, u32 unk1, u32 unk2, u32 unk3, u32 fullscreen, u32 unk4, const String8& title, bbool waitVbl, const String8& shadersFolder, bbool visible) { return 0; }
    virtual void Unk14() {}
    virtual void Unk18() {}
    virtual void Unk1C(u32 unk) {}
    virtual bbool Unk20() { return 1; }
    virtual bbool Unk24() { return 0; }
    virtual bbool Unk28(u32& a, u32& b)
    {
        a = 0;
        b = 0;
        return 0;
    }
    virtual bbool Unk2C() { return m_unk24; }  // whether the game is ending
    virtual void Unk30() { m_unk24 = 0; }
    virtual void Unk34() { m_unk24 = 1; }
    virtual void Unk38() {}
    virtual void Unk3C(s32 x, s32 y, u32 width, u32 height) {}
    virtual void Unk40() {}
    virtual void Unk44() {}
    virtual void Unk48() {}
    virtual f64 GetSeconds() { return 0.0; }
    virtual f64 GetFrameTime() { return 0.0; }
    virtual f32 Unk54() { return 0.0f; }
    virtual bbool Unk58() { return 1; }
    virtual void Unk5C() {}
    virtual bbool Unk60() { return 0; }
    virtual bbool Unk64() { return 0; }
    virtual bbool Unk68() { return 1; }
    virtual bbool Unk6C() { return 0; }
    virtual bbool HasStorage() { return 0; }
    virtual Path GetStorage() { return Path::c_empty; }
    virtual bbool HasOtherStorage() { return 0; }
    virtual Path GetOtherStorage() { return Path::c_empty; }
    virtual bbool Unk80() { return 0; }
    virtual bbool Unk84() { return 1; }
    virtual String8 GetRegion() { return "Region Unknown"; }
    virtual bbool Unk8C() { return 0; }
    virtual bbool Unk90() { return 0; }
    virtual String8 GetCountry() { return "FR"; }
    virtual bbool Unk98() { return 0; }
    virtual bbool Unk9C() { return 0; }
    virtual void UnkA0() = 0;
    virtual void UnkA4() = 0;
    virtual void GetTime(SystemTime& time) {}
    virtual f64 UnkAC() { return 0.0; }
    virtual f64 UnkB0() { return 0.0; }
    virtual bbool UnkB4() { return 1; }
    virtual void GetTicks(u64& ticks) = 0;
    virtual void GetDate(u64& date) = 0;
    virtual void UnkC0() {}
    virtual void UnkC4() = 0;
    virtual void UnkC8() {}
    virtual void UnkCC() {}
    virtual void UnkD0() {}
    virtual bbool ShowMessage(const String8& title, const String8& text, u32 buttons, u32 icon, u32 unk) = 0;
    virtual bbool UnkD8(const String8& title, const String8& text, u32 buttons, u32 icon, u32 unk)
    {
        return ShowMessage(title, text, buttons, icon, unk);
    }
    virtual bbool UnkDC() { return 0; }
    virtual u32 UnkE0() { return 2; }
    virtual bbool UnkE4() { return 0; }
    virtual bbool UnkE8() { return 0; }
    virtual void UnkEC() {}
    virtual void UnkF0() {}
    virtual bbool UnkF4() { return 0; }
    virtual void UnkF8() {}
    virtual void ForEachModule(ModuleFunction function, Writer& writer);
    virtual bbool Unk100() { return 1; }
    virtual void Unk104() = 0;
    virtual bbool Unk108() { return 0; }
    virtual bbool Unk10C() { return 0; }
    virtual bbool Unk110() { return 0; }
    virtual bbool Unk114() { return 0; }
    virtual bbool Unk118() { return 0; }
    virtual void Unk11C() {}
    virtual bbool Unk120() { return 0; }
    virtual bbool Unk124() { return 0; }
    virtual bbool Unk128() { return 0; }
    virtual bbool Unk12C() { return 0; }
    virtual void Unk130() {}
    virtual bbool Unk134() { return 1; }
    virtual bbool Unk138() { return 1; }
    virtual bbool Unk13C() { return 0; }
    virtual bbool Unk140() { return 0; }
    virtual String8 Unk144() { return ""; }

    void SetUnk14(u32 x);
    void SetUnkC(bbool x) { m_unkC = x; }
    void SetSilent(bbool x) { m_silent = x; }
    void AddView(View* view);
    bbool Unk6161F4();

private:
    u32 m_unk4;
    u32 m_unk8;
    bbool m_unkC;
    u32 m_unk10;
    u32 m_unk14;
    u32 m_unk18;
    u32 m_unk1C;
    u32 m_unk20;
    bbool m_unk24;
    u32 m_unk28;
    u32 m_unk2C;
    bbool m_silent;
    u32 m_unk34;
    u32 m_unk38;
    u32 m_unk3C;
    SmallVector<View*, 1, 5> m_views;
};

inline SystemAdapter* GetSystem() ALWAYS_INLINE;
inline SystemAdapter* GetSystem() { return Singleton<SystemAdapter>::s_instance; }

class WiiSystemAdapter : public SystemAdapter {
public:
    enum SoundMode {
        SoundMode_Unknown,
        SoundMode_Mono,
        SoundMode_Stereo,
        SoundMode_Surround
    };

    SoundMode GetSoundMode();
};

}  // namespace engine

#endif  // ENGINE_SYSTEM_ADAPTER_H
