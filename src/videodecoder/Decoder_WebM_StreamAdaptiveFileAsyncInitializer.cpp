#include "Decoder_WebM_StreamAdaptiveFileAsyncInitializer.h"

#include <algorithm>

namespace videodecoder {

static unsigned int s_maxProcessor = 7;

Decoder_WebM_StreamAdaptiveFileAsyncInitializer::Decoder_WebM_StreamAdaptiveFileAsyncInitializer()
    : m_thread(NULL), m_processor(7), m_cancel(false)
{
    m_config.SetDefaults();
}

bool Decoder_WebM_StreamAdaptiveFileAsyncInitializer::Init(unsigned int processor)
{
    m_processor = std::min(s_maxProcessor, processor);
    return true;
}

void Decoder_WebM_StreamAdaptiveFileAsyncInitializer::Shutdown()
{
    Cancel();
    if (m_thread)
    {
        JoinThread(m_thread);
        DestroyThread(m_thread);
        m_thread = NULL;
    }
}

void Decoder_WebM_StreamAdaptiveFileAsyncInitializer::Cancel()
{
    m_cancel = true;
}

bool Decoder_WebM_StreamAdaptiveFileAsyncInitializer::Start(const DecoderConfig& config)
{
    if (!m_files.empty())
    {
        m_config = config;
        ThreadParams params;
        params.m_name = "StreamAdaptiveFileAsyncInitializerThread";
        params.m_processor = m_processor;
        params.m_priority = 3;
        params.m_stackSize = 0x20000;
        params.m_isDetached = false;
        m_thread = CreateThread(ThreadMain, this, params);
        return m_thread != NULL;
    }
    return false;
}

int Decoder_WebM_StreamAdaptiveFileAsyncInitializer::ThreadMain(void* arg)
{
    return static_cast<Decoder_WebM_StreamAdaptiveFileAsyncInitializer*>(arg)->Run();
}

// Returns how many files couldn't be opened
int Decoder_WebM_StreamAdaptiveFileAsyncInitializer::Run()
{
    int failed = 0;
    for (Files::iterator i = m_files.begin(), end = m_files.end(); i != end; ++i)
    {
        Decoder_WebM_StreamAdaptiveFile* file = *i;
        bool result = file->Init(m_config);
        result = result && file->InitState();
        if (!result)
            ++failed;
    }
    m_files.clear();
    return failed;
}

}  // namespace videodecoder
