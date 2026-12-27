#ifndef VIDEODECODER_CLIENTPROFILER_H
#define VIDEODECODER_CLIENTPROFILER_H

namespace videodecoder {

class Consumer;

enum ProfilerEvent {
    ProfilerEvent_Parse,
    ProfilerEvent_DecodeVideo,
    ProfilerEvent_DecodeAudio,
    ProfilerEvent_CopyVideo,
    ProfilerEvent_CopyAudio,
    ProfilerEvent_Stream
};

// Lets the game measure how long the parts of the decoder take
class ClientProfiler {
public:
    virtual ~ClientProfiler();
    virtual void Begin(ProfilerEvent event) = 0;
    virtual void End(ProfilerEvent event) = 0;
    virtual void SetValue(ProfilerEvent event, int value) = 0;
};

class ScopedProfiler {
public:
    ScopedProfiler(Consumer* consumer, ProfilerEvent event);
    ~ScopedProfiler();

private:
    ProfilerEvent m_event;
    ClientProfiler* m_profiler;
};

}  // namespace videodecoder

#endif
