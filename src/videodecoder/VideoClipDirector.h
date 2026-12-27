#ifndef VIDEODECODER_VIDEOCLIPDIRECTOR_H
#define VIDEODECODER_VIDEOCLIPDIRECTOR_H

#include "DecoderCommand.h"
#include "InStream.h"
#include "Memory.h"
#include "Params.h"

#include <vector>

namespace videodecoder {

class DecoderManager;
class Factory;

typedef std::vector<VideoClip*, Allocator<VideoClip*, MemoryTag_VideoClip> > VideoClipList;

// Owns the video clips, and tells their decoders what to do
class VideoClipDirector {
public:
    VideoClipDirector(DecoderManager* manager);
    ~VideoClipDirector();

    DecoderHandle AddVideoClip(const VideoClipParams& params, const DecoderConfig& config, Factory* factory);
    void RemoveVideoClip(DecoderHandle handle);
    bool IsVideoClipRemoved(DecoderHandle handle) const;
    bool IsVideoClipOpen(DecoderHandle handle) const;
    bool IsVideoClipStarving(DecoderHandle handle) const;
    void GetError(DecoderHandle handle, DecoderError& error) const;
    void SeekVideoClip(DecoderHandle handle, double time);
    void Query(DecoderHandle handle, int what, const void* arg);
    void BindConsumer(DecoderHandle handle, Consumer* consumer);
    void UnbindConsumer(DecoderHandle handle);
    void Update();
    void WaitForRemovedClips();
    void PauseAll();
    void ResumeAll();

private:
    void DestroyRemovedClips();
    void UpdateClips();

    VideoClipList m_clips;
    VideoClipList m_removed;
    DecoderManager* m_manager;
    CommandList m_commands;
};

}  // namespace videodecoder

#endif
