#ifndef ENGINE_APPLICATION_FRAMEWORK_H
#define ENGINE_APPLICATION_FRAMEWORK_H

#include "Engine.h"

namespace engine {

// The game's program, from its start to its end
class ApplicationFramework {
public:
    virtual ~ApplicationFramework();
    virtual bbool OnInit(const CommandArgs& args) { return 1; }
    virtual void Unk10();
    virtual void OnShutdown() {}
    virtual void Unk18() {}
    virtual bbool IsFinished() { return 0; }
    virtual void Unk20(const CommandArgs& args) {}
    virtual void Update(f32 time) {}
    virtual bbool Unk28() { return 1; }
    virtual void DrawViewOnScreen();
    virtual void DrawView(View* view);
    virtual void SetTitle(const String8& title) {}
    virtual void SetRoot(const String8& root) {}
    virtual void Unk3C() {}
    virtual void RegisterFileTypes();
    virtual void Unk44() {}
    virtual s32 GetExitCode() { return 0; }
    virtual void RegisterAdapters(const String8& platform) {}

    ApplicationFramework();

    bbool Init(const String8& platform, const String8& commandLine, const Path& path);
    void Run();
    void MainLoop();
    void Exit();

    void RegisterLogFilters(const String8& platform, bbool remote);
    void ParseCommandLine(const CommandArgs& args);
    void SetLanguage(s32 language);

    void UpdateSystemTime();
    void UpdateServices();
    void UpdateGame(f32 time, f32 gameTime);
    void UpdateUnk30C();
    void UpdateOnline(f32 time);
    void UpdateMetronomes(f32 time);
    void Shutdown();

    String8 GetVersion() const;
    void CreateUnk3C();
    void UpdateAutoSave();
    void InitGameLog();

    void Present();
    bbool DrawViews(s32 type, bbool visible);
    void Draw(f32 time);
    void MakeCurrent(View* view);

    static void Unk13B77C();
    void Unk50();
    static void Unk54();
    static void Unk58();

    u32 m_unk4;
    u32 m_unk8;
    bbool m_unkC;
    s32 m_exitCode;
    u32 m_fastExit;
    u32 m_unk18;
};

}  // namespace engine

#endif  // ENGINE_APPLICATION_FRAMEWORK_H
