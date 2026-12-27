#ifndef VIDEODECODER_DECODER_WEBM_MKVREADERCACHESTATS_H
#define VIDEODECODER_DECODER_WEBM_MKVREADERCACHESTATS_H

#include "Log.h"

#include <string.h>

namespace videodecoder {

// How well the cache works
struct Decoder_WebM_MkvReaderCacheStats {
    Decoder_WebM_MkvReaderCacheStats() { memset(this, 0, sizeof(*this)); }

    unsigned int m_reads;
    unsigned int m_heavyReads;
    unsigned int m_lockReads;
    unsigned int m_heavyLockReads;
    unsigned int m_lineBreakLockReads;
    unsigned int m_cacheMisses;
    unsigned int m_onCacheMissCalls;
    unsigned int m_loadRequests;
    unsigned int m_backDiscards;
    unsigned int m_frontDiscards;
};



inline void CacheStatsPrint(const Decoder_WebM_MkvReaderCacheStats& stats)
{
    DECODER_INFO(LogLevel_Medium, "MkvReader Cache Statistics:");
    DECODER_INFO(LogLevel_Medium, "  Reads:                 %u", stats.m_reads);
    DECODER_INFO(LogLevel_Medium, "  Heavy Reads:           %u", stats.m_heavyReads);
    DECODER_INFO(LogLevel_Medium, "  Lock Reads:            %u", stats.m_lockReads);
    DECODER_INFO(LogLevel_Medium, "  Heavy Lock Reads:      %u", stats.m_heavyLockReads);
    DECODER_INFO(LogLevel_Medium, "  Line Break Lock Reads: %u", stats.m_lineBreakLockReads);
    DECODER_INFO(LogLevel_Medium, "  Cache Misses:          %u", stats.m_cacheMisses);
    DECODER_INFO(LogLevel_Medium, "  OnCacheMiss() calls:   %u", stats.m_onCacheMissCalls);
    DECODER_INFO(LogLevel_Medium, "  Load Requests:         %u", stats.m_loadRequests);
    DECODER_INFO(LogLevel_Medium, "  Back Discards:         %u", stats.m_backDiscards);
    DECODER_INFO(LogLevel_Medium, "  Front Discards:        %u", stats.m_frontDiscards);
}

}  // namespace videodecoder

#endif
