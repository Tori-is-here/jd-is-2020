#include "EngineParts.h"

#include "Engine.h"
#include "SoundSystem.h"

#include "Actor.h"
#include "CameraController.h"
#include "ContextIconsManager.h"
#include "FeedbackFXManager.h"
#include "FileCache.h"
#include "GfxAdapter.h"
#include "HandleTable.h"
#include "MetronomeManager.h"
#include "ObjectStates.h"
#include "TaskManager.h"
#include "UITextManager.h"
#include "WorldManager.h"

namespace engine {

void Unk34A678(f32 framesPerSecond);
void Unk2C4944();

Engine g_engine;

// The game never calls this
String8 GetLegacyCachePath() { return String8("cache/legacyconverteddata"); }

Engine::Engine()
{
    m_initialized = 0;
    m_handles = NULL;
    m_unk4 = NULL;
    m_gfx = NULL;
    m_unkC = NULL;
    m_unk10 = NULL;
    m_unk14 = NULL;
    m_unk18 = NULL;
    m_system = NULL;
    m_soundAdapter = NULL;
    m_mic = NULL;
    m_camera = NULL;
    m_fileServer = NULL;
    m_unk30 = NULL;
    m_threads = NULL;
    m_save = NULL;
    m_trc = NULL;
    m_kinect = NULL;
    m_videoFeed = NULL;
    m_gestures = NULL;
    m_userContent = NULL;
    m_unk50 = 0;
    m_loadedResources = NULL;
    m_unk58 = 0;
    m_unk5C = NULL;
    m_sound = NULL;
    m_events = NULL;
    m_unk68 = NULL;
    m_files = NULL;
    m_unk70 = 0;
    m_unk74 = 0;
    m_unk78 = 0;
    m_config = NULL;
    m_unk80 = NULL;
    m_states = NULL;
    m_unk88 = NULL;
    m_resources = NULL;
    m_unk90 = NULL;
    m_unk94 = NULL;
    m_game = NULL;
    m_metronomes = NULL;
    m_soundSystem = NULL;
    m_actorFactory = NULL;
    m_feedbackFX = NULL;
    m_textManager = NULL;
    m_contextIcons = NULL;
    m_packs = NULL;
    m_unkB8 = NULL;
    m_worlds = NULL;
    m_unkC0 = 0;
    m_unkC4 = NULL;
    m_unkC8 = NULL;
    m_unkCC = NULL;
    m_localisation = NULL;
    m_unkD4 = NULL;
    m_installManager = NULL;
    m_httpFiles = NULL;
    m_online = NULL;
    m_unkE4 = NULL;
    m_redeemCodes = NULL;
    m_fileCache = NULL;
    m_unkF0 = NULL;
    m_unkF4 = NULL;
    m_time = 0.0f;
    m_framesPerSecond = 60.0f;
    m_unk100 = 60.0f;
    m_unk104 = 1.0f / 60.0f;
    m_frameTime = 1.0f / 60.0f;
    m_frame = 0;
    m_unk128 = 0;
    m_unk124 = 0;
    m_unk120 = 0;
    FillMemory(&m_systemTime, 0, sizeof(m_systemTime));
    Unk34A678(30.0f);
}

void Unk347624() { g_engine.Create(); }

void Engine::Create()
{
    if (m_initialized)
        return;
    m_initialized = 1;
    TaskManager::Create();
    m_threads = new (MemoryId_Default) WiiThreadManager;
    m_handles = new (MemoryId_Default) HandleTable;
    m_events = new (MemoryId_Default) EventManager;
    m_unk68 = new (static_cast<MemoryId>(14)) Object68;
    View* view = View::Create("main", 1, 0, 1);
    view->Init();
    view->SetMain();
    view->MakeCurrent();
    view = View::Create("mainUI", 1, 1, 0);
    view->Init();
    view->SetRemote();
    m_actorFactory = new (MemoryId_Default) PickableFactory;
    m_unk58 = 0;
    m_config = new (MemoryId_Default) Config;
    m_files = new (MemoryId_Default) FileManager;
    m_unk30 = new (MemoryId_Default) Object2E8;
    m_unk5C = new (MemoryId_Default) Object30C;
    m_soundSystem = new (MemoryId_Default) SoundSystem;
    m_sound = new (MemoryId_Default) SoundManager;
    m_unk90 = new (MemoryId_Default) Object90;
    m_unk94 = new (MemoryId_Default) Object94;
    Actor::CreatePool();
    m_states = new (MemoryId_Default) ObjectStates;
    m_unk88 = new (MemoryId_Default) Object88;
    m_resources = new (MemoryId_Default) ResourceManager;
    m_game = NULL;
    m_packs = new (MemoryId_Default) PackManager;
    m_textManager = new (MemoryId_Default) UITextManager;
    m_contextIcons = new (MemoryId_Default) ContextIconsManager;
    m_worlds = new (MemoryId_Default) WorldManager;
    m_unkC4 = new (MemoryId_Default) Object300;
    m_unkC8 = new (MemoryId_Default) Object2EC;
    m_unkCC = new (MemoryId_Default) ObjectCC;
    m_localisation = new (MemoryId_Default) Localisation;
    m_updated.push_back(m_localisation);
    m_unkD4 = new (MemoryId_Default) Object2F4;
    m_fileCache = new (MemoryId_Default) FileCache;
    m_unkF0 = new (MemoryId_Default) ObjectF0;
    m_unkF4 = new (MemoryId_Default) ObjectF4;
}

void Engine::SetBig(ObjectBig* x) { m_unk80 = reinterpret_cast<GameManager80*>(x); }

Engine::~Engine() {}

void Engine::Unk348A60()
{
    if (!m_initialized)
        return;
    m_initialized = 0;
    delete m_worlds;
    m_worlds = NULL;
    delete m_actorFactory;
    m_actorFactory = NULL;
    delete m_unk18;
    m_unk18 = NULL;
    delete m_unk10;
    m_unk10 = NULL;
    delete m_unkC;
    m_unkC = NULL;
    delete m_unk4;
    m_unk4 = NULL;
    delete m_metronomes;
    m_metronomes = NULL;
    delete m_game;
    m_game = NULL;
    delete m_unk80;
    m_unk80 = NULL;
    if (m_unkB8)
        m_unkB8->Shutdown();
    delete m_unkB8;
    m_unkB8 = NULL;
    delete m_states;
    m_states = NULL;
    Actor::DestroyPool();
    delete m_unk88;
    m_unk88 = NULL;
    if (m_mic)
        m_mic->Unk30();
    delete m_mic;
    m_mic = NULL;
    if (m_sound)
        m_sound->StopAll();
    delete m_sound;
    m_sound = NULL;
    if (m_soundAdapter)
        m_soundAdapter->Shutdown();
    delete m_soundAdapter;
    m_soundAdapter = NULL;
    delete m_unk94;
    m_unk94 = NULL;
    delete m_unk90;
    m_unk90 = NULL;
    delete m_unk5C;
    m_unk5C = NULL;
    delete m_textManager;
    m_textManager = NULL;
    delete m_contextIcons;
    m_contextIcons = NULL;
    delete m_unk68;
    m_unk68 = NULL;
    CameraControllerManager::DeleteAll();
    delete m_events;
    m_events = NULL;
    delete m_unk14;
    m_unk14 = NULL;
    delete m_feedbackFX;
    m_feedbackFX = NULL;
    delete m_kinect;
    m_kinect = NULL;
    delete m_videoFeed;
    m_videoFeed = NULL;
    delete m_gestures;
    m_gestures = NULL;
    delete m_userContent;
    m_userContent = NULL;
    View::DeleteAll();
    delete m_save;
    m_save = NULL;
    Unk2C4944();
    if (m_gfx)
        m_gfx->DestroyBuffers();
    delete m_loadedResources;
    m_loadedResources = NULL;
    delete m_gfx;
    m_gfx = NULL;
    delete m_soundSystem;
    m_soundSystem = NULL;
    delete m_httpFiles;
    m_httpFiles = NULL;
    delete m_fileServer;
    m_fileServer = NULL;
    delete m_unk30;
    m_unk30 = NULL;
    delete m_online;
    m_online = NULL;
    delete m_unkE4;
    m_unkE4 = NULL;
    delete m_redeemCodes;
    m_redeemCodes = NULL;
    delete m_fileCache;
    m_fileCache = NULL;
    delete m_unkF0;
    m_unkF0 = NULL;
    delete m_handles;
    m_handles = NULL;
    delete m_packs;
    m_packs = NULL;
    delete m_installManager;
    m_installManager = NULL;
    delete m_system;
    m_system = NULL;
    delete m_trc;
    m_trc = NULL;
    delete m_threads;
    m_threads = NULL;
    delete m_unkC4;
    m_unkC4 = NULL;
    delete m_unkC8;
    m_unkC8 = NULL;
    delete m_unkCC;
    m_unkCC = NULL;
    delete m_localisation;
    m_localisation = NULL;
    delete m_unkD4;
    m_unkD4 = NULL;
    delete m_resources;
    m_resources = NULL;
    delete m_files;
    m_files = NULL;
    delete m_config;
    m_config = NULL;
    delete m_unkF4;
    m_unkF4 = NULL;
    String8::DestroyPools();
}

void Engine::Unk34A5C0()
{
    if (!m_initialized)
        return;
    m_initialized = 0;
    if (m_unkE4)
        m_unkE4->Shutdown();
    if (m_unkB8)
        m_unkB8->Shutdown();
    if (m_sound)
        m_sound->Shutdown();
    if (m_soundAdapter)
        m_soundAdapter->Stop();
    if (m_unk30)
        m_unk30->Shutdown(1);
}

void Unk34A678(f32 framesPerSecond)
{
    g_engine.m_framesPerSecond = framesPerSecond;
    g_engine.m_unk104 = 1.0f / framesPerSecond;
}

void Engine::Update()
{
    for (u32 i = 0; i < m_updated.size(); ++i)
        m_updated[i]->Update();
}

}  // namespace engine
