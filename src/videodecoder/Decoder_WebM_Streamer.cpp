#include "Decoder_WebM_Streamer.h"
#include "InStream.h"
#include "Thread.h"

namespace videodecoder {



Decoder_WebM_Streamer::Decoder_WebM_Streamer() : m_thread(NULL), m_stop(false), m_initialized(false)
{
}










Decoder_WebM_Streamer::~Decoder_WebM_Streamer()
{
    DECODER_ASSERT(!m_initialized, "Decoder_WebM_Streamer::Shutdown() not called!");
    DECODER_ASSERT(!m_thread, "Decoder_WebM_Streamer::Shutdown() not called!");
}

static unsigned int s_maxProcessor = 7;

bool Decoder_WebM_Streamer::Init(bool useThread, unsigned int processor)
{
    bool result = false;
    if (!m_initialized)
    {
        if (useThread)
        {
            ThreadParams params;
            params.m_name = "VPDecoderStreamerThread";
            params.m_processor = std::min(s_maxProcessor, processor);
            params.m_priority = 4;
            params.m_stackSize = 0x20000;
            params.m_isDetached = false;
            m_thread = CreateThread(ThreadMain, this, params);
        }
        m_initialized = true;
        result = true;
    }
    return result;
}

void Decoder_WebM_Streamer::Shutdown()
{
    if (m_thread)
    {
        m_stop = true;
        JoinThread(m_thread);
        DestroyThread(m_thread);
        m_thread = NULL;
    }
    m_initialized = false;
}

void Decoder_WebM_Streamer::Update() {
    if (m_initialized && !HasThread()) {
        while (!m_requests.IsEmpty())
            ProcessReadRequest();
    }
}








void Decoder_WebM_Streamer::ProcessReadRequest() {
    DECODER_ASSERT(!m_requests.IsEmpty(), "Calling process on empty queue!");
    Decoder_WebM_ReadRequest* request = m_requests.pop();
    DECODER_ASSERT(request, "Invalid entry in the request queue!");

    if (request->m_discarded) {


        DECODER_ASSERT(!m_finished.IsFull(), "full queue should have place in this situation!");
        m_finished.push(request);
        return;
    }

    DECODER_ASSERT(request->m_stream, "Invalid request (stream value not set)!");
    DECODER_ASSERT(request->m_position < request->m_stream->GetSize(), "Invalid buffer (position out of the file)!");
    bool found = request->m_stream->Seek(request->m_position);
    request->m_size = std::min(request->m_size, request->m_stream->GetSize() - request->m_position);
    bool ok;
    if (request->m_stream->HasBuffers())
    {

        DECODER_ASSERT(!bool(request->m_buffer), "Invalid read request (result pointer must be 0)!");
        FBuff* buffer = NULL;
        ok = found && request->m_stream->ReadBuffer(request->m_size, &buffer);
        if (ok)
            request->m_buffer = FBuffPtr(buffer);
    }


    else {
        DECODER_ASSERT(request->m_buffer, "Invalid read request (result pointer 0)!");
        long long read = 0;
        ok = found && request->m_stream->Read(request->m_buffer->GetData(), request->m_size, &read);
        if (ok)
            request->m_buffer->Set(request->m_buffer->GetData(), read);
    }
    request->m_failed = !ok;



    DECODER_ASSERT(!m_finished.IsFull(), "full queue should have place in this situation!");
    m_finished.push(request);
}

void Decoder_WebM_Streamer::Run()
{
    while (!m_stop)
    {
        if (!m_requests.IsEmpty())
            ProcessReadRequest();
        else
            SleepThread(10);
    }
}

int Decoder_WebM_Streamer::ThreadMain(void* arg)
{
    static_cast<Decoder_WebM_Streamer*>(arg)->Run();
    return 0;
}

}  // namespace videodecoder
