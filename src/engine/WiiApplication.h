#ifndef ENGINE_WII_APPLICATION_H
#define ENGINE_WII_APPLICATION_H

#include "ApplicationFramework.h"

namespace engine {

// What the program does differently on the Wii
class WiiApplication : public ApplicationFramework {
public:
    WiiApplication();

    virtual bbool OnInit(const CommandArgs& args);
    virtual void SetRoot(const String8& root);
    virtual s32 GetExitCode() { return 1; }
    virtual void RegisterAdapters(const String8& platform);

private:
    u32 m_unk1C;
};

}  // namespace engine

#endif  // ENGINE_WII_APPLICATION_H
