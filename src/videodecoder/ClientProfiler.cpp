#include "ClientProfiler.h"
#include "Consumer.h"
#include "Log.h"

namespace videodecoder {

ScopedProfiler::ScopedProfiler(Consumer* consumer, ProfilerEvent event)
    : m_event(event)
{



    if (!consumer)


        DECODER_ERROR("null param _consumer not allowed");
    m_profiler = consumer->GetProfiler();
    if (m_profiler)
        m_profiler->Begin(m_event);
}

ScopedProfiler::~ScopedProfiler()
{
    if (m_profiler)
        m_profiler->End(m_event);
}

}  // namespace videodecoder
