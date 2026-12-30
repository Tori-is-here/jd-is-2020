#include "VideoSystem.h"

namespace engine {

VideoLogger::VideoLogger() : m_level(1) {}

bool VideoLogger::ShouldBreak()
{
    return false;
}

unsigned int VideoLogger::GetLevel()
{
    return m_level;
}

void VideoLogger::PrintV(const char*, const char*, unsigned int, const char*, va_list) {}

void VideoLogger::PrintWarningV(const char*, const char*, unsigned int, const char*, va_list) {}

void VideoLogger::PrintInfoV(const char*, const char*, unsigned int, const char*, va_list) {}

}  // namespace engine
