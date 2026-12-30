#ifndef ENGINE_VIDEO_SYSTEM_H
#define ENGINE_VIDEO_SYSTEM_H

#include "EngineTypes.h"
#include "../videodecoder/Log.h"
#include "../videodecoder/Memory.h"
#include "../videodecoder/Thread.h"

namespace videodecoder {
struct DecoderConfig;
struct FacadeParams;
}

namespace engine {

// What the video decoder needs from the engine. The names are guesses

class VideoMemory : public videodecoder::MemoryManager {
public:
    virtual ~VideoMemory() {}
    virtual void* Alloc(size_t size, unsigned int alignment, const char* file, int line, int tag);
    virtual void* Realloc(void* ptr, size_t size, unsigned int alignment, const char* file, int line);
    virtual void Free(void* ptr, const char* file, int line);
    virtual unsigned int GetDefaultAlignment();
};

class VideoLogger : public videodecoder::Logger {
public:
    VideoLogger();
    virtual ~VideoLogger() {}
    virtual bool ShouldBreak();
    virtual unsigned int GetLevel();
    virtual void PrintV(const char* file, const char* function, unsigned int line, const char* format, va_list args);
    virtual void PrintWarningV(const char* file, const char* function, unsigned int line, const char* format,
                               va_list args);
    virtual void PrintInfoV(const char* file, const char* function, unsigned int line, const char* format, va_list args);

    void SetLevel(unsigned int level) { m_level = level; }

private:
    unsigned int m_level;
};

class VideoThreads : public videodecoder::ThreadManager {
public:
    virtual ~VideoThreads() {}
    virtual videodecoder::Thread* Create(videodecoder::ThreadFunction function, void* arg,
                                         const videodecoder::ThreadParams& params);
    virtual void Destroy(videodecoder::Thread* thread);
    virtual void Join(videodecoder::Thread* thread);
    virtual void Sleep(unsigned int milliseconds);
    virtual unsigned int GetProcessor(videodecoder::Thread* thread);
    virtual void SetProcessor(videodecoder::Thread* thread, unsigned int processor);
    virtual int GetPriority(videodecoder::Thread* thread);
    virtual void SetPriority(videodecoder::Thread* thread, int priority);
};

void SetDefaults(videodecoder::FacadeParams& params);
void SetDefaults(videodecoder::DecoderConfig& config);
u32 GetDefaultBufferSize();
u32 GetDefaultReadSize();

}  // namespace engine

#endif  // ENGINE_VIDEO_SYSTEM_H
