#ifndef VIDEODECODER_DECODER_WEBM_PARSINGSTATE_H
#define VIDEODECODER_DECODER_WEBM_PARSINGSTATE_H

#include "mkvparser.hpp"

namespace videodecoder {

// An open WebM file, and the block that was reached in it
class ParsingState : public mkvparser::ClusterCacheClient {
public:
    ParsingState();
    // Whether the library may unload a part of the file
    virtual bool CanRemove(const mkvparser::Cluster* cluster);

    bool Init(mkvparser::IMkvReader* reader);
    void Shutdown();

    mkvparser::Segment* GetSegment() const { return m_segment; }
    const mkvparser::BlockEntry* GetCurrentBlock() const { return m_block; }

    mkvparser::Segment* m_segment;
    const mkvparser::BlockEntry* m_block;
    bool m_endOfFile;

private:
    bool LoadCues();
    void Clear();
};

}  // namespace videodecoder

#endif
