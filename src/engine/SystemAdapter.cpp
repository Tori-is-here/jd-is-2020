#include "SystemAdapter.h"

#include "File.h"

extern "C" {
void zSetAllocHooks(void* (*allocate)(u32 count, u32 size), void (*free)(void* p));
void zSetFileHooks(void* (*open)(const char* path, const char* mode), u32 (*write)(const void* data, u32 size, u32 count, void* file), s32 (*close)(void* file));
}

namespace engine {

static String8 s_moduleName = "";
String8 g_commandLine = "";
static String8 s_unk = "";

// Not used by the game, only its text is left
const char* GetSeparator() { return "\\"; }

// zlib uses the memory and the files of the engine

static void* AllocateForZlib(u32 count, u32 size) { return Allocate(count * size, MemoryId_CommandArgs); }

void FreeForZlib(void* p) { Free(p); }

static void* OpenForZlib(const char* path, const char* mode)
{
    File* file = new File;
    u32 flags = 0;
    switch (*mode)
    {
    case 'r':
        flags = FileMode_Read;
        break;
    case 'w':
        flags = FileMode_Write | FileMode_Create;
        break;
    }
    if (file->Open(Path(path, 0), flags, 0))
        return file;
    return NULL;
}

static u32 WriteForZlib(const void* data, u32 size, u32 count, void* file)
{
    u32 done;
    static_cast<BaseFile*>(file)->Write(data, size * count, &done);
    return done;
}

static s32 CloseForZlib(void* p)
{
    BaseFile* file = static_cast<BaseFile*>(p);
    file->Close();
    delete file;
    return 0;
}

SystemAdapter::SystemAdapter()
    : m_unk8(0), m_unkC(1), m_unk10(0), m_unk14(0), m_unk18(0), m_unk1C(0), m_unk20(0), m_unk24(0), m_silent(0),
      m_unk34(0), m_unk38(0), m_unk3C(0)
{
    zSetAllocHooks(AllocateForZlib, FreeForZlib);
    zSetFileHooks(OpenForZlib, WriteForZlib, CloseForZlib);
}

void SystemAdapter::SetUnk14(u32 x) { m_unk14 = x; }

// The language if it is one of the given ones, or the other
s32 ChooseLanguage(s32 language, const s32* languages, u32 count, s32 other)
{
    if (!languages)
        return language;
    const s32* end = languages + count;
    for (; languages != end; ++languages)
    {
        if (*languages == language)
            return language;
    }
    return other;
}

void GetLanguageName(s32 language, String8& name)
{
    switch (language)
    {
    case Language_English:
        name = "ITF_LANGUAGE_ENGLISH";
        break;
    case Language_French:
        name = "ITF_LANGUAGE_FRENCH";
        break;
    case Language_Japanese:
        name = "ITF_LANGUAGE_JAPANESE";
        break;
    case Language_German:
        name = "ITF_LANGUAGE_GERMAN";
        break;
    case Language_Spanish:
        name = "ITF_LANGUAGE_SPANISH";
        break;
    case Language_Italian:
        name = "ITF_LANGUAGE_ITALIAN";
        break;
    case Language_Korean:
        name = "ITF_LANGUAGE_KOREAN";
        break;
    case Language_Polish:
        name = "ITF_LANGUAGE_POLISH";
        break;
    case Language_Russian:
        name = "ITF_LANGUAGE_RUSSIAN";
        break;
    case Language_TraditionalChinese:
        name = "ITF_LANGUAGE_TRADITIONALCHINESE";
        break;
    case Language_Portuguese:
        name = "ITF_LANGUAGE_PORTUGUESE_BR";
        break;
    case Language_SimplifiedChinese:
        name = "ITF_LANGUAGE_SIMPLIFIEDCHINESE";
        break;
    case Language_Dutch:
        name = "ITF_LANGUAGE_DUTCH";
        break;
    case Language_Danish:
        name = "ITF_LANGUAGE_DANISH";
        break;
    case Language_Norwegian:
        name = "ITF_LANGUAGE_NORWEGIAN";
        break;
    case Language_Swedish:
        name = "ITF_LANGUAGE_SWEDISH";
        break;
    case Language_Finnish:
        name = "ITF_LANGUAGE_FINNISH";
        break;
    case Language_DevReference:
        name = "ITF_LANGUAGE_DEV_REFERENCE";
        break;
    default:
        name = "ITF_LANGUAGE_UNKNOWN";
        break;
    }
}

void SystemAdapter::AddView(View* view)
{
    if (m_views.Find(view) == -1)
        m_views.Add(view);
}

void SystemAdapter::ForEachModule(ModuleFunction function, Writer& writer)
{
    function(s_moduleName.IsEmpty() ? "<UnknownModuleName>" : s_moduleName.CStr(), 0, 0, writer);
}

}  // namespace engine
