#ifndef VIDEODECODER_FACADEIMPL_H
#define VIDEODECODER_FACADEIMPL_H

#include "DecoderHandle.h"
#include "InStream.h"
#include "Params.h"

namespace videodecoder {

class Consumer;
class DecoderManager;
class Factory;
class VideoClipDirector;

class FacadeImpl {
public:
    FacadeImpl();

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
    void GetError(DecoderHandle handle, DecoderError& error) const;
    void SeekVideoClip(DecoderHandle handle, double time);
    void Query(DecoderHandle handle, int what, const void* arg);
    void BindConsumer(DecoderHandle handle, Consumer* consumer);
    void UnbindConsumer(DecoderHandle handle);
    void PauseAll();
    void ResumeAll();

private:
    FacadeParams m_params;
    Factory* m_factory;
    DecoderManager* m_manager;
    VideoClipDirector* m_director;
};

}  // namespace videodecoder

#endif
