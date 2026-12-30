#include "VideoSystem.h"
#include "../videodecoder/Params.h"

namespace engine {

void SetDefaults(videodecoder::FacadeParams& params)
{
    params.SetDefaults();
    SetDefaults(params.m_decoder);
}

void SetDefaults(videodecoder::DecoderConfig& config)
{
    config.SetDefaults();
    config.m_loadBuffering.m_bufferCount = 6;
    config.m_loadBuffering.m_bufferSize = 128 * 1024;
    config.m_loadBuffering.m_unkC = 64 * 1024;
}

u32 GetDefaultBufferSize()
{
    videodecoder::DecoderConfig config;
    SetDefaults(config);
    return config.m_loadBuffering.m_bufferSize;
}

u32 GetDefaultReadSize()
{
    videodecoder::DecoderConfig config;
    SetDefaults(config);
    return config.m_loadBuffering.m_unkC;
}

}  // namespace engine
