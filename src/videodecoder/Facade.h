#ifndef VIDEODECODER_FACADE_H
#define VIDEODECODER_FACADE_H

#include "DecoderHandle.h"
#include "InStream.h"
#include "Params.h"

namespace videodecoder {

class Consumer;
class FacadeImpl;
class Logger;
class MemoryManager;
class ThreadManager;

// The part of the video decoder that the game uses
class Facade {
public:
    static void Create(MemoryManager* memoryManager, ThreadManager* threadManager, Logger* logger);
    static void Destroy();
    static Facade* GetInstance() { return s_instance; }

    Facade();
    ~Facade();

    bool Init(const FacadeParams& params);
    void Shutdown();
    bool IsInitialized();
    void Update();
    void WaitForRemovedClips();

    DecoderHandle AddVideoClip(const VideoClipParams& params, const DecoderConfig* config);
    void RemoveVideoClip(DecoderHandle handle);
    bool IsVideoClipRemoved(DecoderHandle handle) const;
    bool IsVideoClipOpen(DecoderHandle handle) const;
    bool IsVideoClipStarving(DecoderHandle handle) const;
    DecoderError GetError(DecoderHandle handle) const;
    void SeekVideoClip(DecoderHandle handle, double time);
    void Query(DecoderHandle handle, int what, const void* arg);
    void BindConsumer(DecoderHandle handle, Consumer* consumer);
    void UnbindConsumer(DecoderHandle handle);
    void PauseAll();
    void ResumeAll();

private:
    static Facade* s_instance;

    FacadeImpl* m_impl;
};

}  // namespace videodecoder

#endif
