#include "ApplicationFramework.h"
#include "CameraController.h"
#include "ClipPlayerPool.h"
#include "ContextIconsManager.h"
#include "FeedbackFXManager.h"
#include "FileCache.h"
#include "GameLog.h"
#include "GfxAdapter.h"
#include "Memory.h"
#include "MetronomeManager.h"
#include "UITextManager.h"
#include "VideoManager.h"
#include "WorldManager.h"

#include <math.h>
#include <stdlib.h>
#include <time.h>
#include <revolution/gx.h>

namespace engine {

enum ShutdownType {
    ShutdownType_None,
    ShutdownType_Power,
    ShutdownType_Reset
};

extern s32 g_shutdownType;
extern OSThreadQueue g_shutdownQueue;

// Which adapters a log entry is for
enum LogPlatform {
    LogPlatform_Win32 = 1 << 0,
    LogPlatform_X360 = 1 << 1,
    LogPlatform_PS3 = 1 << 2,
    LogPlatform_Wii = 1 << 3
};

// The game has only this function's string
static const char* GetConvertedDataPath()
{
    return "cache/legacyconverteddata";
}

typedef bbool (*FileTypeHandler)(const Path& path);

void Unk14991C();
void Unk347624();
void Unk2455E0();
void Unk2456D0();
void Unk245708();
void Unk34A678(f32 framesPerSecond);
void Unk2C4854();
void CreateAnimation3DBuffers();
void DestroyAnimation3DBuffers();
void UpdateSound(f32 seconds);
void Unk23CD54();
void Unk347404();
void Unk663630();
u32 GetDataVersion();
void SetSystemEventHandler(bbool (*handler)(u32 event));
void RegisterFileType(const String8& extension, FileTypeHandler handler);

struct Object530 {
    // The game has one copy of this getter and GXGetTexObjUserData. GXTexture.c isn't linked yet, so
    // the linker can't find the twin by itself. Once it is, this should return m_unk10
    s32 GetUnk10() const ALWAYS_INLINE
    {
        return (s32)GXGetTexObjUserData(reinterpret_cast<const GXTexObj*>(this));
    }

    u8 m_unk0[0x10];
    s32 m_unk10;
};
extern Object530* g_unkD530;

extern String8 g_commandLine;
static bbool s_quit;

bbool LoadTpl(const Path& path);

static void PowerCallback()
{
    OSReport("PowerCallback called.");
    if (g_shutdownType == ShutdownType_None)
    {
        g_shutdownType = ShutdownType_Power;
        OSWakeupThread(&g_shutdownQueue);
    }
}

static void ResetCallback()
{
    OSReport("ResetCallback called.");
    if (g_shutdownType == ShutdownType_None)
    {
        g_shutdownType = ShutdownType_Reset;
        OSWakeupThread(&g_shutdownQueue);
    }
}

ApplicationFramework::ApplicationFramework() : m_unk4(0), m_unk8(0), m_unkC(1), m_exitCode(0), m_fastExit(-1), m_unk18(0)
{
    SetThread(0);
    String8::CreatePools();
}

ApplicationFramework::~ApplicationFramework()
{
    Unk13B77C();
}

void ApplicationFramework::RegisterLogFilters(const String8& platform, bbool remote)
{
    String8 name(platform);
    name.ToLower();

    LogFilter::Create();
    LogFilter::Get()->Add("TCPAdapter_ITF", 0x4F);
    LogFilter::Get()->Add("NetworkServices", 0x47);
    LogFilter::Get()->Add("HTTPFileServiceProvider_Hermes", 0x47);
    LogFilter::Get()->Add("HTTPFileServiceProvider_Wii", LogPlatform_Wii);
    LogFilter::Get()->Add("OnlineAdapter_Hermes", 0x47);
    LogFilter::Get()->Add("OnlineAdapter_WII", LogPlatform_Wii);
    LogFilter::Get()->Add("InstallManager", 0x4F);
    LogFilter::Get()->Add("RedeemCodeAdapter_PS3", LogPlatform_PS3);
    LogFilter::Get()->Add("RedeemCodeAdapter_X360", LogPlatform_X360);
    LogFilter::Get()->Add("RedeemCodeAdapter_WIN32", LogPlatform_Win32);
    LogFilter::Get()->Add("RedeemCodeAdapter_WII", LogPlatform_Wii);
    LogFilter::Get()->Add("KinectAdapter_fake", 0x4D);
    LogFilter::Get()->Add("KinectAdapter_x360", LogPlatform_X360);
    LogFilter::Get()->Add("VideoFeedAdapter_fake", 0x4D);
    LogFilter::Get()->Add("VideoFeedAdapter_x360", LogPlatform_X360);
    LogFilter::Get()->Add("GestureAdapter_MoveSpace", 0x4D);
    LogFilter::Get()->Add("GestureAdapter_KinectGesture", LogPlatform_X360);
    LogFilter::Get()->Add("UserGeneratedContent_fake", 0x49);
    LogFilter::Get()->Add("UserGeneratedContent_PS3", LogPlatform_PS3);
    LogFilter::Get()->Add("UserGeneratedContent_x360", LogPlatform_X360);
    CreateUnk3C();
    RegisterAdapters(platform);
    InitGameLog();
    LogFilter::Get()->Add("FileManager_ITF", 0x4F);
    LogFilter::Get()->Add("Adapter_Savegame", 0xFF);
    LogFilter::Get()->Add("SoundAdapter_XAudio", 0x43);
    LogFilter::Get()->Add("SoundAdapter_PS3", LogPlatform_PS3);
    LogFilter::Get()->Add("SoundAdapter_WII", LogPlatform_Wii);
    LogFilter::Get()->Add("MicAdapter_win32", 0x41);
    LogFilter::Get()->Add("MicAdapter", LogPlatform_Wii);
    LogFilter::Get()->Add("MicAdapter_x360", LogPlatform_X360);
    LogFilter::Get()->Add("MicAdapter_PS3", LogPlatform_PS3);
    LogFilter::Get()->Add("CamAdapter_Win32", LogPlatform_Win32);
    LogFilter::Get()->Add("CamAdapter_PS3", LogPlatform_PS3);
    LogFilter::Get()->Add("CamAdapter_x360", LogPlatform_X360);
}

void ApplicationFramework::ParseCommandLine(const CommandArgs& args)
{
    String8 value;

    if (args.Find("no_warnings", value))
    {
        if (value.ToU32())
            GetConfig()->m_noWarnings = 1;
        else
            GetConfig()->m_noWarnings = 0;
    }
    if (args.Find("no_soundfree", value))
    {
        if (value.ToU32())
            GetConfig()->m_soundFree = 0;
    }
    if (args.Find("editor", value))
    {
        if (value.ToU32() == 1)
            GetConfig()->m_editor = 0;
    }
    if (args.Find("nologos", value))
    {
        if (value.ToU32() == 1)
            GetConfig()->m_logos = 0;
        else if (value.ToU32() == 0)
            GetConfig()->m_logos = 1;
    }
    if (args.Find("nosave", value))
    {
        if (value.ToU32() == 1)
            GetConfig()->m_save = 0;
        else if (value.ToU32() == 0)
            GetConfig()->m_save = 1;
    }
    if (args.Find("notrc", value))
    {
        if (value.ToU32() == 1)
            GetConfig()->m_trc = 0;
        else if (value.ToU32() == 0)
            GetConfig()->m_trc = 1;
    }
    if (args.Find("norewards", value))
    {
        if (value.ToU32() == 1)
            GetConfig()->m_rewards = 0;
    }
    if (args.Find("inputfocus", value))
    {
        if (value.ToU32() == 1)
            GetConfig()->m_inputFocus = 1;
    }
    if (args.Find("onlinemode", value))
    {
        s32 mode = value.ToU32();
        if (mode != 0)
        {
            if (mode == 1)
                GetConfig()->m_inputFocus = 1;
            else
                GetConfig()->m_inputFocus = 0;
            if (args.Find("onlinesession", value))
                GetConfig()->m_onlineSession = value;
            else
                GetConfig()->m_onlineSession = "UNSET_NAME";
            GetConfig()->m_onlineMode = mode;
            if (args.Find("onlinedebug", value))
                GetConfig()->m_onlineDebug = value.ToU32();
        }
    }
    if (args.Find("fastexit", value))
        m_fastExit = value.ToU32() == 1;
    if (args.Find("assert", value))
    {
        if (value.Equals("-1"))
            GetConfig()->m_assertMode = -1;
        else
            GetConfig()->m_assertMode = value.ToU32();
    }
    if (!args.Find("graphic", value))
        GetConfig()->m_noGraphics = 1;
    GetConfig()->m_remote = args.Has("remote");
    if (args.Has("silent"))
        GetConfig()->m_silent = 1;

    String8 root;
    if (args.Find("root", root))
    {
        if (root[root.GetLength() - 1] != '\\' && root[root.GetLength() - 1] != '/')
            root += "/";
        GetConfig()->m_root = root;
    }

    String8 map;
    if (args.Find("map", map))
        GetConfig()->m_map = map;

    GetConfig()->m_capture.Init(args);

    if (args.Find("language", value))
        GetConfig()->m_language = value.ToS32();
    if (args.Find("reopenLastOpenedScene", value))
        g_engine.m_config->m_reopenLastScene = value.ToS32() != 0;
    if (args.Has("simulatecrash"))
        GetConfig()->m_simulateCrash = 1;
    if (args.Find("port", value))
        GetConfig()->m_port = value.ToU32();
    if (args.Has("disableundo"))
        GetConfig()->m_disableUndo = 1;
    if (args.Has("disableautofocus"))
        GetConfig()->m_disableAutoFocus = 1;
    if (args.Has("disablescheduler"))
        GetConfig()->m_disableScheduler = 1;
    if (args.Has("disablestats"))
        GetConfig()->m_disableStats = 1;
    if (args.Find("waitvbl", value))
        g_engine.m_config->m_waitVbl = value.ToS32() != 0;
    if (args.Find("shadersFolder", value))
        GetConfig()->m_shadersFolder = value;
    GetConfig()->m_hiddenAtBoot = args.Has("hiddenatboot");
    if (args.Find("fps", value))
        GetConfig()->m_framesPerSecond = value.ToF32();
    GetConfig()->m_scheduler = !args.Has("scheduleroff");
    if (args.Find("nosound", value))
        GetConfig()->m_noSound = 1;
    if (args.Find("player_nodamage", value))
    {
        if (value.ToU32())
            GetConfig()->m_noDamage = 1;
    }
    if (args.Find("appPath", value))
        GetConfig()->m_appPath = value.CStr();
    if (args.Find("enableDS", value))
        g_engine.m_config->m_enableDS = value.Equals("true", 1);
    if (args.Find("gml", value))
        GetConfig()->m_gameLog = value;
}

static bbool CreateMainWindow()
{
    GetSystem()->Init();
    if (GetConfig()->m_capture.m_enabled)
    {
        GetConfig()->m_width = 1920;
        GetConfig()->m_height = 1080;
    }
    if (!GetSystem()->CreateMainWindow(GetConfig()->m_width, GetConfig()->m_height, 16, 0, 0, GetConfig()->m_fullscreen,
                                    GetConfig()->m_unk2C, GetConfig()->m_title, GetConfig()->m_waitVbl,
                                    GetConfig()->m_shadersFolder, !GetConfig()->m_hiddenAtBoot))
        return 0;

    if (GetConfig()->m_silent)
        GetSystem()->SetSilent(1);
    else
        GetSystem()->SetSilent(0);
    if (GetInput())
    {
        GetInput()->Init();
        OSSetPowerCallback(PowerCallback);
        OSSetResetCallback(ResetCallback);
    }
    return 1;
}

bbool OnSystemEvent(u32 event);

static inline void SetCommandLine(const String8& commandLine)
{
    g_commandLine.Set(commandLine);
}

bbool ApplicationFramework::Init(const String8& platform, const String8& commandLine, const Path& path)
{
    SetCommandLine(commandLine);
    Unk347624();

    String8 text;
    text.Set(commandLine);
    CommandArgs args("map", text);
    ParseCommandLine(args);
    if (!OnInit(args))
        return 0;
    srand(time(NULL));

    RegisterLogFilters(platform, GetConfig()->m_remote);
    GetSoundAdapter()->Init(GetConfig()->m_unkC4);

    String8 title;
    String8 branch("undefined");
    branch.Set(String8("JD2020_MAIN_LEGACY"));
    title.SetFormat("Ubi Art Framework %s %s - port:%d - branch:%s", GetGfx()->GetName().CStr(), GetVersion().CStr(), 1001, branch.CStr());
    GetConfig()->m_title = title;

    Unk3C();
    SetRoot(GetConfig()->m_root);
    if (!CreateMainWindow())
        return 0;

    GetFileServer()->Init();
    GetFileServer()->Mount(Path("patch", 0), 0, 3, 0);
    GetFileServer()->Mount(Path("bundle", 0), 0, 1, 0);

    g_engine.SetLoadedResources(new (MemoryId_World) Resources);
    if (GetConfig()->m_assertMode != -1)
    {
        Assert::s_mode = 0;
        Assert::AddMode(GetConfig()->m_assertMode);
    }
    g_engine.SetMetronomes(new (MemoryId_Default) MetronomeManager);
    GetInstallManager()->Init();
    if (!GetConfig()->m_remote)
        SetRoot(GetConfig()->m_root);
    if (GetFiles()->HasUnk4C())
    {
        g_engine.m_resources->EnableUnk0();
        g_engine.m_resources->EnableUnk1();
    }
    Unk2455E0();

    if (!GetConfig()->m_map.IsEmpty())
    {
        Path map = GetFiles()->MakePath(GetConfig()->m_map);
        bbool resolve = 1;
        Path resolved = resolve ? GetFiles()->Resolve(map, 1) : map;
        if (!GetFileServer()->Exists(resolved))
            GetConfig()->m_map.Clear();
    }
    if (!GetConfig()->m_map.IsEmpty())
        GetConfig()->m_editor = 0;

    GetUnk300()->Init();
    g_engine.SetFeedbackFX(new (MemoryId_Default) FeedbackFXManager);
    GetFiles()->SetApplication(reinterpret_cast<ApplicationFramework*>(m_unkC));

    String8 language;
    if (GetConfig()->m_language != -1)
    {
        GetLanguageName(GetConfig()->m_language, language);
        SetLanguage(GetConfig()->m_language);
    }
    else
        SetLanguage(17);
    RegisterFileTypes();
    GetUnk2EC()->Init();
    Unk20(args);
    if (GetConfig()->m_simulateCrash)
        ++*(int*)0;
    if (GetConfig()->m_disableUndo)
        GetUnk324()->SetUnk4(0);
    if (GetConfig()->m_disableAutoFocus)
        GetSystem()->SetUnkC(0);
    if (GetConfig()->m_disableStats)
        GetGfx()->SetStats(0);
    if (g_engine.m_unkB8)
        g_engine.m_unkB8->Unk10(1, 4, 0, 4, 1);
    g_engine.SetBig(new (MemoryId_Game) ObjectBig);
    f32 framesPerSecond = GetConfig()->m_framesPerSecond ? GetConfig()->m_framesPerSecond : GetGfx()->GetFramesPerSecond();
    Unk34A678(framesPerSecond);
    SetTitle(GetConfig()->m_title);

    for (u32 i = 0; i < 2; ++i)
    {
        Vector<View*>& views = View::s_views[i];
        for (u32 j = 0; j < views.size(); ++j)
        {
            View* view = views[j];
            view->SetViewport(0.0f, 1.0f, 0, 0, GetGfx()->GetWidth(), GetGfx()->GetHeight());
        }
    }
    u32 world = GetGfx()->m_worlds.GetActive();
    GetMainView()->SetViewport(0.0f, 1.0f, 0, 0, GetGfx()->GetWidth(), GetGfx()->GetHeight());
    GetMainView()->SetWorld(world);
    GetSystem()->AddView(View::s_main);
    GetRemoteView()->SetViewport(0.0f, 1.0f, 0, 0, 1280, 720);
    View::s_remote->SetWorld(GetGfx()->m_worlds.GetActive());
    Camera* camera = View::s_remote->GetCamera();
    camera->m_fieldOfView = 0.34906584f;
    f32 slope = tan(0.17453292f);
    GetRemoteView()->GetCamera()->SetPosition(Vec3(0.0f, 0.0f, 360.0f / slope));
    GetSystem()->AddView(View::s_remote);

    if (g_engine.m_kinect)
        g_engine.m_kinect->Init();
    g_engine.m_unk80->Init();
    ClipPlayerPool::Get().Init();
    GetResources()->Init();
    Path unused;
    SetSystemEventHandler(OnSystemEvent);
    if (g_engine.m_redeemCodes)
        g_engine.m_redeemCodes->Init();
    GetWorldManager()->Init();
    Unk2C4854();
    GetSound()->Init();
    if (GetConfig()->m_noSound)
        GetSound()->SetVolume(-100.0f);
    if (g_engine.m_camera)
        g_engine.m_camera->Init();
    g_engine.m_feedbackFX->Init();
    CameraControllerManager::Start(CameraControllerManager::Camera_Both);
    GetGfx()->SetBackground(Color::Black());
    if (!GetConfig()->m_capture.m_enabled)
        GetSystem()->Unk3C(GetConfig()->m_unkC, GetConfig()->m_unk10, GetConfig()->m_width, GetConfig()->m_height);
    GetInputEvents()->AddListener(g_engine.m_game, 1);
    if (GetConfig()->m_noDamage)
        g_engine.m_game->SetNoDamage(1);
    GetFileServer()->Unk64();
    g_engine.m_game->Init(args);
    if (g_engine.m_save && GetConfig()->m_save)
    {
        g_engine.m_save->Init();
        g_engine.m_save->SetUnk28(1);
    }
    if (GetFileCache())
        GetFileCache()->Init();
    GetSystem()->Unk44();
    GetSystem()->UnkC0();
    Unk50();
    CreateSingleton<Object2DC>();
    GetUnk2DC()->InitUnk28();
    GetResources()->InitLoaders();

    u32 version = GetDataVersion();
    if (version && GetConfig()->m_dataVersion > version)
    {
        String8 message;
        message.SetFormat("ENGINE IS TOO OLD for this data folder.\nPlease get a more recent version.\n\nYour version is:\t%u\nVersion needed:\t%u\n\nIT'S STRONGLY ADVISED TO SAFE STOP HERE, EXIT NOW ?",
                          version, GetConfig()->m_dataVersion);
        if (GetSystem()->ShowMessage("Version error", message, 0x22, 1, 0) == 0)
            return 0;
    }

    g_engine.m_textManager->Init();
    g_engine.m_contextIcons->Init();
    GetUnk2F4()->Init();
    VideoManager::Create();
    if (!GetConfig()->m_editor)
        GetVideos()->SetLogLevel(2);
    Unk10();
    if (!Unk28())
        return 0;
    CreateAnimation3DBuffers();
    if (g_engine.m_videoFeed)
        g_engine.m_videoFeed->Init();
    if (g_engine.m_gestures)
        g_engine.m_gestures->Init();
    if (g_engine.m_userContent)
        g_engine.m_userContent->Init();
    g_engine.m_unkF4->Init();
    return 1;
}

void ApplicationFramework::SetLanguage(s32 language)
{
    g_engine.m_localisation->SetLanguage(language, 1);
}

// The game has only this function's strings. It isn't known how they were used
static bbool IsCommandLineSeparator(const String8& text)
{
    return text.Equals("cmdline.txt") || text.Equals("\n") || text.Equals(";") || text.Equals("\r") || text.Equals("") || text.Equals("##");
}

void ApplicationFramework::UpdateSystemTime()
{
    ResetThreadMemory();
    SystemTime time;
    GetSystem()->GetTime(time);
    g_engine.m_systemTime = time;
    ++g_engine.m_frame;
    GetWorldManager()->BeginFrame();
    GameLog::Get()->SetFrame(g_engine.m_frame);
}

void ApplicationFramework::UpdateServices()
{
    g_engine.m_online->GetUnk2C()->Update();
    g_engine.m_online->GetUnk28()->Update();
    g_engine.m_online->GetUnk4()->Update();
    g_engine.m_online->GetUnk30()->Update();
    g_engine.m_online->GetUnkC()->Update();
    g_engine.m_online->GetUnk10()->Update();
    if (g_engine.m_unkB8)
        g_engine.m_unkB8->Update();
}

void ApplicationFramework::UpdateGame(f32 time, f32 gameTime)
{
    g_engine.m_contextIcons->Update();
    g_engine.m_game->Update(time);
    g_engine.m_unk80->Update(time);
    GetWorldManager()->Update(time);
    g_engine.m_unk80->Unk1C(gameTime);
    g_engine.m_unk80->Unk24(time);
}

void ApplicationFramework::UpdateUnk30C()
{
    GetUnk30C()->Update();
}

void ApplicationFramework::UpdateOnline(f32 time)
{
    UpdateSound(time);
    if (g_engine.m_mic)
        g_engine.m_mic->Update();
}

void ApplicationFramework::UpdateMetronomes(f32 time)
{
    if (!g_engine.m_game->IsPaused())
    {
        if (g_engine.m_game->GetUnk14())
        {
            bbool stopped = g_engine.m_metronomes->IsStopped(0);
            if (stopped)
                g_engine.m_metronomes->Start(0);
            g_engine.m_metronomes->Update(0, g_engine.m_frameTime);
            if (stopped)
                g_engine.m_metronomes->Stop(0);
        }
        else
            g_engine.m_metronomes->Update(0, time);
    }
}

void ApplicationFramework::Run()
{
    MainLoop();
}

void ApplicationFramework::MainLoop()
{
    bbool finished = 0;
    while (!finished)
    {
        UpdateAutoSave();
        Unk23CD54();
        GetThreadManager()->Update();
        GetSystem()->Unk1C(0);
        bbool active = GetSystem()->Unk20();
        if (s_quit)
            active = 0;
        if (active)
        {
            f32 time = GetSystem()->GetFrameTime();
            CaptureConfig& capture = GetConfig()->m_capture;
            if (capture.m_enabled)
                time = capture.GetFrameTime();
            GetInputEvents()->SetFrameTime(time);
            g_engine.m_frameTime = time;
            g_engine.m_time += time;
            if (g_engine.m_game->IsPaused())
                time = 0.0f;
            time *= g_engine.m_game->GetTimeScale();
            UpdateOnline(time);
            if (!GetSystem()->Unk6161F4())
                GetUnkD870()->Update(time);
            GetUnk2F4()->Update();
            GetInstallManager()->Update();
            GetUnk2E4()->Update(time);
            GetUnk2E0()->Update(time);
            UpdateSystemTime();
            UpdateServices();
            if (g_engine.m_kinect)
            {
                bbool unk = 1;
                if (g_unkD530)
                    unk = g_unkD530->GetUnk10() == 2;
                g_engine.m_kinect->Update(unk);
            }
            if (g_engine.m_videoFeed)
                g_engine.m_videoFeed->Update();
            if (g_engine.m_gestures)
                g_engine.m_gestures->Update();
            if (g_engine.m_userContent)
                g_engine.m_userContent->Update();
            UpdateGame(time, time);
            Update(time);
            UpdateMetronomes(g_engine.m_frameTime);
            g_engine.m_game->ClearUnk14();
            UpdateUnk30C();

            View* view = View::s_current;
            if (!GetInput()->IsUnk44() && !GetInput()->HasUnk40())
            {
                Draw(time);
                Present();
            }
            MakeCurrent(view);
            GetWorldManager()->EndFrame();
            GetResources()->Update();
            g_engine.m_resources->Update(0);
            if (GetInput())
                GetInput()->Update(time);
            g_engine.Update();
            if (GetVideos())
                GetVideos()->Update(time);
            if (g_engine.m_camera)
                g_engine.m_camera->Update();
            if (g_engine.m_save && GetConfig()->m_save)
                g_engine.m_save->Update();
            if (g_engine.m_unkE4)
                g_engine.m_unkE4->Update(time);
            if (g_engine.m_redeemCodes)
                g_engine.m_redeemCodes->Update(time);
            GetGfx()->Unk294();
            if (GetInputEvents())
                GetInputEvents()->SendEvents();
        }
        finished = IsFinished();
        if (!finished && !active)
        {
            UpdateServices();
            UpdateUnk30C();
            Sleep(10);
        }
    }

    if (m_fastExit != -1)
        m_exitCode = m_fastExit;
    else if (finished)
        m_exitCode = GetExitCode();
}

// Ends without freeing everything
void ApplicationFramework::Shutdown()
{
    if (!g_engine.m_initialized)
        return;

    if (GetUnk2F8())
        GetUnk2F8()->Shutdown();
    if (GetUnk2E8())
        GetUnk2E8()->Shutdown(1);
    if (GetFileCache())
        GetFileCache()->Shutdown();
    if (GetSystem())
        GetSystem()->Unk34();
    if (GetResources())
        GetResources()->ShutdownLoaders(1);
    if (GetWorldManager())
        GetWorldManager()->StopLoading();
    if (g_engine.m_unk80)
        g_engine.m_unk80->Unk30();
    Unk54();
    if (Singleton<Object2DC>::Exists())
        GetUnk2DC()->Unk23E470(1);
    if (GetVideos())
    {
        GetVideos()->WaitForClosedVideos();
        GetVideos()->Shutdown();
    }
    if (g_engine.m_camera)
        g_engine.m_camera->Shutdown();
    if (g_engine.m_mic)
        g_engine.m_mic->Unk34();
    if (GetInput())
        GetInput()->Shutdown();
    if (g_engine.m_redeemCodes)
        g_engine.m_redeemCodes->Shutdown();
    Unk245708();
    if (GetGfx())
    {
        GetGfx()->m_worlds.Shutdown();
        GetGfx()->Shutdown();
    }
    if (GetSystem())
        GetSystem()->Unk14();
    if (g_engine.m_packs)
        g_engine.m_packs->Shutdown();
    Unk58();
    g_engine.Unk34A5C0();
    OnShutdown();
}

void ApplicationFramework::Exit()
{
    if (m_exitCode)
    {
        Shutdown();
        return;
    }

    if (GetUnk2F8())
        GetUnk2F8()->Shutdown();
    if (!g_engine.m_initialized)
        return;

    if (GetSystem())
    {
        GetSystem()->Unk34();
        GetSystem()->SetSilent(1);
    }
    Unk18();
    if (GetResources())
        GetResources()->ShutdownLoaders(0);
    if (GetWorldManager())
        GetWorldManager()->WaitForAll();
    Unk44();
    if (g_engine.m_unk80)
        g_engine.m_unk80->Unk2C();
    if (GetVideos())
        GetVideos()->WaitForClosedVideos();
    if (GetWorldManager())
        GetWorldManager()->Shutdown();
    Unk347404();
    Unk663630();
    if (Singleton<Object2DC>::Exists())
        GetUnk2DC()->Unk23E470(0);
    DestroySingleton<Object2DC>();
    if (GetVideos())
    {
        GetVideos()->Shutdown();
        delete GetVideos();
    }
    if (GetInput())
        GetInput()->Shutdown();
    if (g_engine.m_redeemCodes)
        g_engine.m_redeemCodes->Shutdown();
    if (GetGfx())
        GetGfx()->m_worlds.Shutdown();
    if (g_engine.m_userContent)
        g_engine.m_userContent->Shutdown();
    if (g_engine.m_kinect)
        g_engine.m_kinect->Shutdown();
    if (g_engine.m_videoFeed)
        g_engine.m_videoFeed->Shutdown();
    if (g_engine.m_gestures)
        g_engine.m_gestures->Shutdown();
    if (g_engine.m_camera)
        g_engine.m_camera->Shutdown();
    if (g_engine.m_mic)
        g_engine.m_mic->Unk30();
    if (GetFileServer())
    {
        GetFileServer()->Unmount(Path("bundle", 0));
        GetFileServer()->Unmount(Path("patch", 0));
    }
    Unk2456D0();
    g_engine.m_resources->Update(1);
    g_engine.m_resources->SetUnk44(0);
    g_engine.Init();
    if (g_engine.m_unk80)
        g_engine.m_unk80->Shutdown();
    if (GetGfx())
        GetGfx()->Shutdown();
    if (GetSystem())
        GetSystem()->Unk14();
    g_engine.Unk348A60();
    DestroyAnimation3DBuffers();
    OnShutdown();
}

String8 ApplicationFramework::GetVersion() const
{
    u32 version = GetDataVersion();
    String8 result(" - BETA");
    if (version)
        result.SetFormat(" - CL %u", version);
    return result;
}

void ApplicationFramework::Unk10()
{
    if (GetInput())
        GetInput()->Unk24();
    GetUnk2E8()->Unk2F80D8();
}

// These types need no work on the Wii
static bbool LoadDep(const Path& path) { return 1; }
static bbool LoadFcg(const Path& path) { return 1; }
static bbool LoadMcg(const Path& path) { return 1; }
static bbool LoadAsc(const Path& path) { return 1; }
static bbool LoadM3d(const Path& path) { return 1; }
static bbool LoadS3d(const Path& path) { return 1; }
static bbool LoadA3d(const Path& path) { return 1; }

// These types can't be loaded by themselves
static bbool LoadGmt(const Path& path) { return 0; }
static bbool LoadScene(const Path& path) { return 0; }
static bbool LoadTexture(const Path& path) { return 0; }
static bbool LoadSkl(const Path& path) { return 0; }
static bbool LoadAnm(const Path& path) { return 0; }
static bbool LoadPbk(const Path& path) { return 0; }

void ApplicationFramework::RegisterFileTypes()
{
    RegisterFileType("tpl", LoadTpl);
    RegisterFileType("dep", LoadDep);
    RegisterFileType("fcg", LoadFcg);
    RegisterFileType("mcg", LoadMcg);
    RegisterFileType("gmt", LoadGmt);
    RegisterFileType("isc", LoadScene);
    RegisterFileType("tsc", LoadScene);
    RegisterFileType("png", LoadTexture);
    RegisterFileType("tga", LoadTexture);
    RegisterFileType("skl", LoadSkl);
    RegisterFileType("anm", LoadAnm);
    RegisterFileType("asc", LoadAsc);
    RegisterFileType("pbk", LoadPbk);
    RegisterFileType("m3d", LoadM3d);
    RegisterFileType("s3d", LoadS3d);
    RegisterFileType("a3d", LoadA3d);
}

void ApplicationFramework::CreateUnk3C()
{
    g_engine.m_trc = new (MemoryId_Default) TRCManagerAdapter;
}

void ApplicationFramework::UpdateAutoSave()
{
    f32 time = g_engine.m_time;
    static f32 s_lastTime = time;
    if (time - s_lastTime > 60.0f)
        s_lastTime = time;
}

void ApplicationFramework::InitGameLog()
{
    if (!GetConfig()->m_gameLog.IsEmpty())
    {
        String8 name(GetConfig()->m_gameLog);
        if (name.Equals("auto"))
            name.Set(GameLog::Get()->GetDefaultName());
        String8 prefix("rfp:");
        String8 path = prefix + name;
        GameLog::Get()->Open(path.CStr());
    }
}

void ApplicationFramework::Unk50()
{
}

void ApplicationFramework::Unk54()
{
}

void ApplicationFramework::Unk58()
{
}

// The functions below belong to files that aren't decompiled yet. The game has one copy of all
// functions with the same code
void CaptureConfig::Init(const CommandArgs& args)
{
}

void GestureAdapter::Update()
{
}

void Engine::Init()
{
}

}  // namespace engine
