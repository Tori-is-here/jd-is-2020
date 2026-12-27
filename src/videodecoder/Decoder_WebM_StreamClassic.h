#ifndef VIDEODECODER_DECODER_WEBM_STREAMCLASSIC_H
#define VIDEODECODER_DECODER_WEBM_STREAMCLASSIC_H

#include "Decoder_WebM_MkvReader.h"
#include "Decoder_WebM_MkvReaderCache.h"
#include "Decoder_WebM_Parser.h"
#include "Decoder_WebM_ParsingState.h"

namespace videodecoder {

// Reads a video that is one file
class Decoder_WebM_StreamClassic : public Decoder_WebM_Stream {
public:
    Decoder_WebM_StreamClassic();
    virtual bool Init(InStream* stream, const DecoderConfig* config);
    virtual void Shutdown();
    virtual void Update();
    virtual bool AdvanceToNextBlock();
    virtual SeekResult DoSeek(int frame, bool unk, int track, int* found);
    virtual mkvparser::Segment* GetSegment() { return m_state.m_segment; }
    virtual const mkvparser::Segment* GetSegment() const { return m_state.m_segment; }
    virtual const mkvparser::Cues* GetCues() { return m_state.m_segment->GetCues(); }
    virtual const mkvparser::BlockEntry* GetCurrentBlock() { return m_state.m_block; }
    virtual void Resume();
    virtual void Pause();
    virtual bool CanSeek();
    virtual int GetBufferedPercent();
    virtual const char* GetName() { return m_reader.GetName(); }
    virtual bool IsStarving() { return m_starving; }
    virtual bool IsEndOfStream() { return m_state.m_endOfFile; }
    virtual mkvparser::IMkvReader* GetReader() { return &m_reader; }
    virtual const mkvparser::IMkvReader* GetReader() const { return &m_reader; }

private:
    bool InitState();
    const mkvparser::BlockEntry* GetFirstBlock();
    const mkvparser::BlockEntry* GetNextBlock();
    bool IsBlockLoaded(const mkvparser::BlockEntry* block);
    void SetStarving(bool starving);

    Decoder_WebM_MkvReaderCache m_cache;
    MkvReader<Decoder_WebM_MkvReaderCache> m_reader;
    ParsingState m_state;
    InStream* m_stream;
    unsigned int m_bitRate;
    bool m_starving;  // waits until enough of the file is loaded
    bool m_starting;
    bool m_readAhead;  // whether to go on reading ahead after that
};

}  // namespace videodecoder

#endif
