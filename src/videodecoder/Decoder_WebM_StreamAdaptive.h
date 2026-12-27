#ifndef VIDEODECODER_DECODER_WEBM_STREAMADAPTIVE_H
#define VIDEODECODER_DECODER_WEBM_STREAMADAPTIVE_H

#include "Decoder_WebM_Parser.h"
#include "Decoder_WebM_StreamAdaptiveFile.h"
#include "Decoder_WebM_StreamAdaptiveFileAsyncInitializer.h"
#include "Decoder_WebM_StreamAdaptivePlaylist.h"

#include <vector>

namespace videodecoder {

// Reads a video that is several files with different qualities, and goes from one
// to another depending on how fast they load
class Decoder_WebM_StreamAdaptive : public Decoder_WebM_Stream {
public:
    Decoder_WebM_StreamAdaptive();
    virtual bool Init(InStream* stream, const DecoderConfig* config);
    virtual void Shutdown();
    virtual void Update();
    virtual bool AdvanceToNextBlock();
    virtual SeekResult DoSeek(int frame, bool unk, int track, int* found);
    virtual mkvparser::Segment* GetSegment() { return m_active ? m_active->GetSegment() : NULL; }
    virtual const mkvparser::Segment* GetSegment() const { return m_active ? m_active->GetSegment() : NULL; }
    virtual const mkvparser::Cues* GetCues() { return m_active ? m_active->GetCues() : NULL; }
    virtual const mkvparser::BlockEntry* GetCurrentBlock() { return m_active ? m_active->GetCurrentBlock() : NULL; }
    virtual void Resume() {}
    virtual void Pause() {}
    virtual bool CanSeek() { return true; }
    virtual int GetBufferedPercent() { return 0; }
    virtual const char* GetName();
    virtual bool IsStarving() { return m_starving; }
    virtual bool IsEndOfStream() { return m_active ? m_active->IsEndOfFile() : false; }
    virtual mkvparser::IMkvReader* GetReader() { return m_active ? m_active->GetReader() : NULL; }
    virtual const mkvparser::IMkvReader* GetReader() const { return m_active ? m_active->GetReader() : NULL; }

private:
    typedef Decoder_WebM_StreamAdaptiveFile File;
    typedef std::vector<File*, Allocator<File*, MemoryTag_Cache> > Files;

    long long GetTime() const { return m_active ? m_active->GetTime() : 0; }

    bool CreateFiles();
    void DestroyFiles();
    bool InitAndActivateFirstRepresentation();
    bool InitOtherRepresentations();
    bool SwitchRepresentation(long long time, bool isSeeking);
    void UpdatePlaylist(long long time);
    File* ChooseRepresentation(long long time, long long end) const;
    // Find the next version that can be used. Returns NULL if there is none.
    File* FindHigherRepresentation(File* file) const;
    File* FindLowerRepresentation(File* file) const;
    void UpdateFiles(long long time);
    bool IsStillStarving(long long time) const;

    File* m_active;
    InStream_MPD* m_stream;
    DecoderConfig m_config;
    long long m_frameTime;
    bool m_starving;  // waits until enough of the video is loaded
    Files m_files;    // sorted from low to high quality
    Decoder_WebM_StreamAdaptivePlaylist m_playlist;
    Decoder_WebM_StreamAdaptiveFileAsyncInitializer m_initializer;
};

}  // namespace videodecoder

#endif
