#ifndef VIDEODECODER_DECODER_WEBM_STREAMADAPTIVEFILEASYNCINITIALIZER_H
#define VIDEODECODER_DECODER_WEBM_STREAMADAPTIVEFILEASYNCINITIALIZER_H

#include "Decoder_WebM_StreamAdaptiveFile.h"
#include "Thread.h"

#include <vector>

namespace videodecoder {

// Opens files on a thread, so that the video can already start
class Decoder_WebM_StreamAdaptiveFileAsyncInitializer {
public:
    typedef std::vector<Decoder_WebM_StreamAdaptiveFile*, Allocator<Decoder_WebM_StreamAdaptiveFile*, MemoryTag_Cache> > Files;

    Decoder_WebM_StreamAdaptiveFileAsyncInitializer();

    bool Init(unsigned int processor);
    void Shutdown();

    template <class I>
    bool Start(I first, I last, const DecoderConfig& config)
    {
        if (!m_thread)
        {
            m_files.insert(m_files.end(), first, last);
            return Start(config);
        }
        return false;
    }

private:
    bool Start(const DecoderConfig& config);
    static int ThreadMain(void* arg);
    int Run();
    void Cancel();

    Files m_files;
    Thread* m_thread;
    unsigned int m_processor;
    bool m_cancel;
    DecoderConfig m_config;
};

}  // namespace videodecoder

#endif
