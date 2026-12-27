#ifndef VIDEODECODER_DECODER_WEBM_STREAMADAPTIVE_H
#define VIDEODECODER_DECODER_WEBM_STREAMADAPTIVE_H

#include "Decoder_WebM_Parser.h"

namespace videodecoder {

// Reads a video that has several versions, and changes between them
class Decoder_WebM_StreamAdaptive : public Decoder_WebM_Stream {
public:
    Decoder_WebM_StreamAdaptive();
    virtual ~Decoder_WebM_StreamAdaptive();
    virtual bool Init(InStream* stream, const DecoderConfig* config);
    virtual void Shutdown();
    virtual void Update();
    virtual bool AdvanceToNextBlock();
    virtual SeekResult DoSeek(int frame, bool unk, int track, int* found);
    virtual mkvparser::Segment* GetSegment();
    virtual const mkvparser::Segment* GetSegment() const;
    virtual const mkvparser::Cues* GetCues();
    virtual const mkvparser::BlockEntry* GetCurrentBlock();
    virtual void Resume();
    virtual void Pause();
    virtual bool CanSeek();
    virtual int GetBufferedPercent();
    virtual const char* GetName();
    virtual bool IsStarving();
    virtual bool IsEndOfStream();
    virtual mkvparser::IMkvReader* GetReader();
    virtual const mkvparser::IMkvReader* GetReader() const;

private:
    unsigned char m_unk4[0xD4];
};

}  // namespace videodecoder

#endif
