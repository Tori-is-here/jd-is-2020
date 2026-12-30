#ifndef VIDEODECODER_DECODER_WEBM_STREAMER_H
#define VIDEODECODER_DECODER_WEBM_STREAMER_H

#include "FBuff.h"
#include "LLQueue.h"

namespace videodecoder {

class InStream;
class Thread;

// A part of the file to read
struct Decoder_WebM_ReadRequest {
    Decoder_WebM_ReadRequest() : m_buffer(NULL)
    {
        m_discarded = false;
        m_position = 0;
        m_size = 0;
        m_failed = false;
        m_stream = NULL;
    }

    FBuffPtr m_buffer;
    long long m_position;
    long long m_size;
    bool m_discarded;  // nobody needs the result any more
    bool m_failed;
    InStream* m_stream;
};

// Reads parts of files, on a thread of its own if the stream has none
class Decoder_WebM_Streamer {
public:
    enum { RequestQueueCapacity = 16 };

    static unsigned int GetRequestQueueCapacity() { return RequestQueueCapacity; }

    Decoder_WebM_Streamer();
    ~Decoder_WebM_Streamer();

    bool Init(bool useThread, unsigned int processor);
    void Shutdown();
    void Update();

    void PushRequest(Decoder_WebM_ReadRequest* request) { m_requests.push(request); }
    bool IsRequestQueueFull() const { return m_requests.IsFull(); }
    Decoder_WebM_ReadRequest* PopFinishedRequest() { return m_finished.pop(); }
    bool IsFinishedQueueEmpty() const { return m_finished.IsEmpty(); }
    bool HasThread() const { return m_thread != NULL; }

private:
    void ProcessReadRequest();
    void Run();
    static int ThreadMain(void* arg);

    typedef LLQueue<Decoder_WebM_ReadRequest*, RequestQueueCapacity> RequestQueue;

    RequestQueue m_requests;
    RequestQueue m_finished;
    Thread* m_thread;
    bool m_stop;
    bool m_initialized;
};

}  // namespace videodecoder

#endif
