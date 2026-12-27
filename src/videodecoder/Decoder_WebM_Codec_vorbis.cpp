#include "Decoder_WebM_Codec_vorbis.h"

#include "Log.h"

#include <string.h>

namespace videodecoder {

// One of the three header packets at the start of a Vorbis stream
struct HeaderPacket {
    const unsigned char* m_data;
    unsigned int m_size;
};

Codec_Vorbis::Codec_Vorbis()
    : m_packetCount(0),
      m_initialized(false)
{
    memset(&m_packet, 0, sizeof(m_packet));
    memset(&m_info, 0, sizeof(m_info));
    memset(&m_comment, 0, sizeof(m_comment));
    memset(&m_dsp, 0, sizeof(m_dsp));
    memset(&m_block, 0, sizeof(m_block));
}

// Reads a size that is stored as a run of 255s and a last, smaller byte
static unsigned int ReadLacedSize(const unsigned char*& data)
{
    unsigned int size = 0;
    while (*data >= 255)
    {
        size += 255;
        data++;
    }
    size += *data++;
    return size;
}

// WebM stores the three Vorbis headers in one block:
//   - the number of packets minus one, which is always 2
//   - the sizes of the first two packets
//   - the packets, where the last one fills the rest of the block
// Returns false if the sizes do not add up.
static bool ConvertHeaderDataToPackets(HeaderPacket* packets, const unsigned char* data, unsigned int size)
{
    const unsigned char* cur = data;
    bool result = false;
    const unsigned char* end = data + size;
    const unsigned int count = *cur++;

    if (count == 2)
    {
        packets[0].m_size = ReadLacedSize(cur);
        packets[1].m_size = ReadLacedSize(cur);
        packets[2].m_size = end - cur - packets[0].m_size - packets[1].m_size;

        for (int i = 0; i < 3; i++)
        {
            packets[i].m_data = cur;
            cur += packets[i].m_size;
        }

        result = cur == end;
    }
    else
    {
        DECODER_LOG(LogLevel_Medium, "Unexpected number of header packets in webm file. Expected 2, found %d", count);
    }

    return result;
}

bool Codec_Vorbis::Init(const unsigned char* header, unsigned int size)
{
    bool result = false;

    if (!m_initialized)
    {
        if (header && size)
        {
            // The first header begins the stream
            m_packet.b_o_s = 1;

            // Split the header block
            HeaderPacket packets[3];
            memset(packets, 0, sizeof(packets));

            result = ConvertHeaderDataToPackets(packets, header, size);
            if (result)
            {
                // The info and comment are filled in by the three headers
                vorbis_info_init(&m_info);
                vorbis_comment_init(&m_comment);

                for (int i = 0; i < 3; i++)
                {
                    m_packet.bytes = packets[i].m_size;
                    m_packet.packet = const_cast<unsigned char*>(packets[i].m_data);
                    result = result && vorbis_synthesis_headerin(&m_info, &m_comment, &m_packet) == 0;
                    m_packet.b_o_s = 0;
                    m_packet.packetno++;
                    m_packetCount++;
                }

                // The decoder can only be set up when all headers are read
                result = result && vorbis_synthesis_init(&m_dsp, &m_info) == 0;
                result = result && vorbis_block_init(&m_dsp, &m_block) == 0;
            }
        }
        else
        {
            DECODER_LOG(LogLevel_Medium, "WebM video contains audio track but no audio header!");
        }

        m_initialized = result;
    }

    return result;
}

void Codec_Vorbis::Shutdown()
{
    vorbis_block_clear(&m_block);
    vorbis_dsp_clear(&m_dsp);
    vorbis_comment_clear(&m_comment);
    vorbis_info_clear(&m_info);
    m_initialized = false;
}

bool Codec_Vorbis::Decode(const unsigned char* data, unsigned int size)
{
    bool result = m_initialized;

    if (result)
    {
        m_packet.bytes = size;
        m_packet.packet = const_cast<unsigned char*>(data);
        result = result && vorbis_synthesis(&m_block, &m_packet) == 0;
        result = result && vorbis_synthesis_blockin(&m_dsp, &m_block) == 0;

        if (result)
        {
            m_packet.b_o_s = 0;
            m_packet.packetno++;
            m_packetCount++;
        }

        m_packet.bytes = 0;
        m_packet.packet = NULL;
    }

    return result;
}

bool Codec_Vorbis::GetFrame(AudioFrame* frame)
{
    bool result = m_initialized;

    if (result)
    {
        frame->m_sampleCount = vorbis_synthesis_pcmout(&m_dsp, &frame->m_samples);
        frame->m_sampleOffset = 0;
    }

    return result;
}

bool Codec_Vorbis::ReleaseFrame(AudioFrame* frame)
{
    bool result = m_initialized;

    if (result)
        result = result && vorbis_synthesis_read(&m_dsp, frame->m_sampleCount) == 0;

    return result;
}

void Codec_Vorbis::OnSeek()
{
    if (m_initialized && vorbis_synthesis_restart(&m_dsp) != 0)
        DECODER_LOG(LogLevel_Low, "Couldn't restart vorbis dsp.");
}

}  // namespace videodecoder
