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
    virtual SeekResult Seek(int frame, bool unk, int track, int* found);
    virtual const mkvparser::Segment* GetSegment();
    virtual void Unk24();
    virtual const mkvparser::Cues* GetCues();
    virtual const mkvparser::BlockEntry* GetCurrentBlock();
    virtual void Resume();
    virtual void Pause();
    virtual bool CanSeek();
    virtual int Unk3C();
    virtual const char* GetName();
    virtual bool IsStarving();
    virtual bool Unk48();
    virtual mkvparser::IMkvReader* GetReader();

private:
    unsigned char m_unk4[0xD4];
};

}  // namespace videodecoder

#endif
