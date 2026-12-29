#include "WiiApplication.h"

#include "SinCos.h"  // not used here, but the constants in it belong to this file

namespace engine {

void Unk1258A4();

WiiApplication::WiiApplication() : m_unk1C(0)
{
    Unk1258A4();
}

void WiiApplication::SetRoot(const String8& root)
{
    if (!root.IsEmpty())
        GetFiles()->SetRoot(root);
    else
        GetFiles()->SetRoot(String8("/"));
}

// The game has only this function's string
static const char* GetVersionName()
{
    return "v1";
}

void WiiApplication::RegisterAdapters(const String8& platform)
{
    LogFilter::Get()->Add("GFXAdapter_WII", 1 << 3);
    LogFilter::Get()->Add("SystemAdapter_WII", 1 << 3);
}

bbool WiiApplication::OnInit(const CommandArgs& args)
{
    u32 platform = 5;
    GetFiles()->SetPlatform(platform);
    return 1;
}

}  // namespace engine
