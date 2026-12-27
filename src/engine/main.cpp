#include "Memory.h"
#include "WiiApplication.h"

#include <revolution/base/PPCArch.h>
#include <revolution/dvd.h>
#include <revolution/os.h>
#include <revolution/vi.h>
#include <string.h>

namespace engine {

static MemoryStartup s_memoryStartup;

// How the paired-single instructions read and write numbers
class Quantization {
public:
    static void Init()
    {
        asm
        {
            // u8, u16, s8 and s16
            li r3, 4
            oris r3, r3, 4
            mtspr GQR2, r3
            li r3, 5
            oris r3, r3, 5
            mtspr GQR3, r3
            li r3, 6
            oris r3, r3, 6
            mtspr GQR4, r3
            li r3, 7
            oris r3, r3, 7
            mtspr GQR5, r3
        }
    }
    static void Set6(u32 type, u32 scale)
    {
        register u32 value = scale << 8 | type;
        value = value << 16 | value;
        asm { mtspr GQR6, value }
    }
};

static void OnError(OSError error, OSContext* context, u32 dsisr, u32 dar)
{
    for (;;)
        ;
}

static void SetErrorHandlers()
{
    __OSFpscrEnableBits = 0;
    OSSetErrorHandler(OS_ERROR_DSI, (OSErrorHandler)OnError);
    OSSetErrorHandler(OS_ERROR_ISI, (OSErrorHandler)OnError);
    OSSetErrorHandler(OS_ERROR_ALIGNMENT, (OSErrorHandler)OnError);
    OSSetErrorHandler(OS_ERROR_PROTECTION, (OSErrorHandler)OnError);
    OSSetErrorHandler(OS_ERROR_PROGRAM, (OSErrorHandler)OnError);
}

}  // namespace engine

using namespace engine;

void main(int argc, char** argv)
{
    Quantization::Init();
    Quantization::Set6(7, 15);
    VIInit();
    VISetBlack(TRUE);
    VIFlush();
    DVDInit();
    SetErrorHandlers();

    char commandLine[1024] = {0};
    u32 length = 0;
    for (u32 i = 1; i < argc; ++i)
    {
        if (length)
            commandLine[length++] = ';';
        u32 argumentLength = strlen(argv[i]);
        Memory::Copy(commandLine + length, argv[i], argumentLength);
        length += argumentLength;
    }

    WiiApplication application;
    if (application.Init("WII", commandLine, Path("", 0)))
        application.Run();
    application.Exit();
}
