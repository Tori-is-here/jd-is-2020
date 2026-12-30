#ifndef VIDEODECODER_LOG_H
#define VIDEODECODER_LOG_H

#include <stdarg.h>
#include <stddef.h>

// Class and function names in this folder are guesses, unless they appear in the
// game's own log messages (file names and the names given by __FUNCTION__).

namespace videodecoder {

// How much a message matters. Less important ones can be hidden.
enum LogLevel {
    LogLevel_Low,
    LogLevel_Medium,
    LogLevel_High
};

class Logger {
public:
    virtual ~Logger() {}
    virtual bool ShouldBreak() = 0;
    virtual unsigned int GetLevel() = 0;
    virtual void PrintV(const char* file, const char* function, unsigned int line, const char* format,
                        va_list args) = 0;
    virtual void PrintWarningV(const char* file, const char* function, unsigned int line, const char* format,
                               va_list args) = 0;
    virtual void PrintInfoV(const char* file, const char* function, unsigned int line, const char* format,
                            va_list args) = 0;

    void Print(const char* file, const char* function, unsigned int line, const char* format, ...);
    void PrintWarning(const char* file, const char* function, unsigned int line, const char* format, ...);
    void PrintInfo(const char* file, const char* function, unsigned int line, const char* format, ...);

    static unsigned int GetCurrentLevel();
};

extern Logger* g_logger;

inline Logger* GetLogger() { return g_logger; }

inline void Logger::Print(const char* file, const char* function, unsigned int line, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    PrintV(file, function, line, format, args);
    va_end(args);
}

inline void Logger::PrintWarning(const char* file, const char* function, unsigned int line,
                                 const char* format, ...)
{
    va_list args;
    va_start(args, format);
    PrintWarningV(file, function, line, format, args);
    va_end(args);
}

inline void Logger::PrintInfo(const char* file, const char* function, unsigned int line, const char* format,
                              ...)
{
    va_list args;
    va_start(args, format);
    PrintInfoV(file, function, line, format, args);
    va_end(args);
}

inline unsigned int Logger::GetCurrentLevel()
{
    return g_logger ? g_logger->GetLevel() : LogLevel_Medium;
}

}  // namespace videodecoder

#define DECODER_LOG(level, ...)                                                          \
    if (videodecoder::g_logger && videodecoder::Logger::GetCurrentLevel() <= (level))    \
    videodecoder::GetLogger()->Print(__FILE__, __FUNCTION__, __LINE__, __VA_ARGS__)

#define DECODER_WARN(level, ...)                                                         \
    if (videodecoder::g_logger && videodecoder::Logger::GetCurrentLevel() <= (level))    \
    videodecoder::GetLogger()->PrintWarning(__FILE__, __FUNCTION__, __LINE__, __VA_ARGS__)

#define DECODER_INFO(level, ...)                                                         \
    if (videodecoder::g_logger && videodecoder::Logger::GetCurrentLevel() <= (level))    \
    videodecoder::GetLogger()->PrintInfo(__FILE__, __FUNCTION__, __LINE__, __VA_ARGS__)

// Stops in the debugger by turning on single stepping for one instruction
#define DECODER_BREAK()                                                                    \
    {                                                                                      \
        register unsigned int msr, step;                                                   \
        asm {                                                                              \
            mfmsr msr;                                                                     \
            ori step, msr, 0x400;                                                          \
            mtmsr step;                                                                    \
            mtmsr msr;                                                                     \
        }                                                                                  \
    }

#define DECODER_ASSERT(condition, ...)                                                     \
    if (!(condition) && videodecoder::g_logger) {                                          \
        videodecoder::GetLogger()->Print(__FILE__, __FUNCTION__, __LINE__, __VA_ARGS__);   \
        if (videodecoder::g_logger->ShouldBreak())                                         \
            DECODER_BREAK();                                                               \
    }

#define DECODER_ERROR(message)                                                             \
    if (videodecoder::g_logger) {                                                          \
        videodecoder::g_logger->Print(__FILE__, __FUNCTION__, __LINE__, message);          \
        if (videodecoder::g_logger->ShouldBreak())                                         \
            DECODER_BREAK();                                                               \
    }

#endif
