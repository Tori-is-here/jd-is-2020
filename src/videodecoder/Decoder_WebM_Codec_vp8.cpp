#include "Decoder_WebM_Codec_vp8.h"

#include "Log.h"
#include "vpx/vp8dx.h"

#include <string.h>

// These two functions were added to libvpx for the game
extern "C" {
vpx_codec_err_t vpx_codec_startup(vpx_codec_iface_t* iface, const void* cfg);
vpx_codec_err_t vpx_codec_shutdown(vpx_codec_iface_t* iface);
}

namespace videodecoder {

Codec_VP8::Codec_VP8()
    : m_initialized(false)
{
    memset(&m_codec, 0, sizeof(m_codec));
}

// Opens the codec. Without a configuration, every setting is zero.
bool Codec_VP8::Init(const vpx_codec_dec_cfg_t* config)
{
    vpx_codec_dec_cfg_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    if (config)
    {
        memcpy(&cfg, config, sizeof(cfg));
    }

    // This also checks that the header and library versions agree
    vpx_codec_err_t error = vpx_codec_dec_init(&m_codec, vpx_codec_vp8_dx(), &cfg, 0);

    if (error != VPX_CODEC_OK)
    {
        DECODER_LOG(LogLevel_Low, "WebM vpx error: %s", vpx_codec_err_to_string(error));
        return false;
    }

    m_initialized = true;
    return true;
}

// Closes the codec, if it was opened
void Codec_VP8::Shutdown()
{
    if (m_initialized)
    {

        vpx_codec_err_t error = vpx_codec_destroy(&m_codec);
        if (error != VPX_CODEC_OK)
            DECODER_LOG(LogLevel_Low, "WebM vpx error: %s", vpx_codec_err_to_string(error));
        m_initialized = false;
    }
}

// Decodes one compressed frame. GetFrame() returns the picture.
bool Codec_VP8::Decode(const unsigned char* data, unsigned int size)
{
    // No user data and no deadline
    vpx_codec_err_t error = vpx_codec_decode(&m_codec, data, size, NULL, 0);

    if (error != VPX_CODEC_OK)
    {
        DECODER_LOG(LogLevel_Low, "WebM vpx error: %s", vpx_codec_err_to_string(error));
        return false;
    }

    return true;
}

bool Codec_VP8::GetFrame(VideoFrame* image)
{
    vpx_codec_iter_t iter = NULL;
    vpx_image_t* frame = vpx_codec_get_frame(&m_codec, &iter);

    if (frame)
    {
        image->m_data[0] = frame->planes[VPX_PLANE_Y];
        image->m_format.m_planes[0].m_stride = frame->stride[VPX_PLANE_Y];
        image->m_format.m_planes[0].m_width = frame->d_w;
        image->m_format.m_planes[0].m_height = frame->d_h;

        image->m_data[1] = frame->planes[VPX_PLANE_U];
        image->m_format.m_planes[1].m_stride = frame->stride[VPX_PLANE_U];
        image->m_format.m_planes[1].m_width = frame->d_w / 2;
        image->m_format.m_planes[1].m_height = frame->d_h / 2;

        image->m_data[2] = frame->planes[VPX_PLANE_V];
        image->m_format.m_planes[2].m_stride = frame->stride[VPX_PLANE_V];
        image->m_format.m_planes[2].m_width = frame->d_w / 2;
        image->m_format.m_planes[2].m_height = frame->d_h / 2;

        return true;
    }

    return false;
}

void Codec_VP8::Startup(const CodecConfig& config)
{
    CodecConfig cfg;
    cfg.m_unk0 = config.m_unk0;
    for (int i = 0; i < 8; i++)
        cfg.m_unk4[i] = config.m_unk4[i];
    vpx_codec_startup(vpx_codec_vp8_dx(), &cfg);
}

void Codec_VP8::ShutdownLibrary()
{
    vpx_codec_shutdown(vpx_codec_vp8_dx());
}

}  // namespace videodecoder
