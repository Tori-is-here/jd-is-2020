#include "String8.h"

namespace engine {

enum Platform {
    Platform_PC,
    Platform_X360,
    Platform_PS3,
    Platform_Orbis,
    Platform_Ctr,
    Platform_Wii,
    Platform_EmuWii,
    Platform_Vita,
    Platform_WiiU,
    Platform_Ipad,
    Platform_Durango,
    Platform_Invalid = -1
};

// The platform with this name, in any case
u32 GetPlatform(const String8& text)
{
    String8 name(text);
    name.ToLower();
    if (name.Equals("pc"))
        return Platform_PC;
    if (name.Equals("x360"))
        return Platform_X360;
    if (name.Equals("ps3"))
        return Platform_PS3;
    if (name.Equals("orbis"))
        return Platform_Orbis;
    if (name.Equals("ctr"))
        return Platform_Ctr;
    if (name.Equals("wii"))
        return Platform_Wii;
    if (name.Equals("emuwii"))
        return Platform_EmuWii;
    if (name.Equals("vita"))
        return Platform_Vita;
    if (name.Equals("cafe"))
        return Platform_WiiU;
    if (name.Equals("wiiu"))
        return Platform_WiiU;
    if (name.Equals("ipad"))
        return Platform_Ipad;
    if (name.Equals("durango"))
        return Platform_Durango;
    return Platform_Invalid;
}

String8 GetPlatformName(const u32& platform)
{
    switch (platform)
    {
    case Platform_PC:
        return String8("PC");
    case Platform_X360:
        return String8("X360");
    case Platform_PS3:
        return String8("PS3");
    case Platform_Orbis:
        return String8("ORBIS");
    case Platform_Ctr:
        return String8("CTR");
    case Platform_Wii:
        return String8("WII");
    case Platform_EmuWii:
        return String8("EMUWII");
    case Platform_Vita:
        return String8("VITA");
    case Platform_WiiU:
        return String8("WIIU");
    case Platform_Ipad:
        return String8("IPAD");
    case Platform_Durango:
        return String8("DURANGO");
    default:
        return String8("Invalid platform");
    }
}

}  // namespace engine
