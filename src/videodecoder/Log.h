#ifndef VIDEODECODER_LOG_H
#define VIDEODECODER_LOG_H

#include <stdarg.h>
#include <stddef.h>

// Class and function names in this folder are guesses, unless they appear in the
// game's own log messages (file names and the names given by __FUNCTION__).

namespace videodecoder {

enum LogLevel {
    LogLevel_Error,
    LogLevel_Warning
};

class Logger {
public:
    virtual ~Logger();
    virtual void Unk0C();
    virtual unsigned int GetLevel();
    virtual void PrintV(const char* file, const char* function, unsigned int line, const char* format,
                        va_list args);

    void Print(const char* file, const char* function, unsigned int line, const char* format, ...);

    static unsigned int GetCurrentLevel();
};

extern Logger* g_logger;

inline Logger* GetLogger() { return g_logger; }

}  // namespace videodecoder

#define DECODER_LOG(level, ...)                                                          \
    if (videodecoder::g_logger && videodecoder::Logger::GetCurrentLevel() <= (level))    \
    videodecoder::GetLogger()->Print(__FILE__, __FUNCTION__, __LINE__, __VA_ARGS__)

#endif
