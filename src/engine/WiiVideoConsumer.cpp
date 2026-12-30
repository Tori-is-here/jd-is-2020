#include "WiiVideoConsumer.h"

#include "Engine.h"
#include "GfxAdapter.h"
#include "Texture.h"

#include <revolution/os.h>

namespace engine {

namespace {

// Only one thread at a time can use the locked cache
class CacheMutex {
public:
    CacheMutex() { OSInitMutex(&m_mutex); }
    void Lock() { OSLockMutex(&m_mutex); }
    void Unlock() { OSUnlockMutex(&m_mutex); }

private:
    OSMutex m_mutex;
};

const u32 c_tileHeight = 4;
const u32 c_lineSize = 32;       // of the cache
const u32 c_bufferSize = 0x400;  // for a line of a picture

}  // namespace

WiiVideoConsumer::WiiVideoConsumer(const VideoConsumerSettings& settings) : VideoConsumer(settings) {}

WiiVideoConsumer::~WiiVideoConsumer() { DestroyTexture(); }

void WiiVideoConsumer::CreateTexture(s32 width, s32 height)
{
    TextureSettings settings;
    settings.m_width = width;
    settings.m_height = height;
    settings.m_levels = 1;
    settings.m_type = 0;
    m_texture = CreateBlankTexture(settings, GetTexturePath());
}

void WiiVideoConsumer::DestroyTexture()
{
    if (m_texture.IsValid())
    {
        DestroyBlankTexture(m_texture.Get());
        m_texture.Clear();
    }
}

void* WiiVideoConsumer::BeginDraw() { return GetGfx()->BeginTextureTarget(m_texture.Get()); }

void WiiVideoConsumer::EndDraw(void* previous)
{
    if (m_texture.IsValid())
        GetGfx()->EndTextureTarget(m_texture.Get(), previous);
}

// Copies a line of the picture into the same line of its tiles, which are 8
// pixels wide
static inline void CopyLine(f64* to, const f64* from, u32 count)
{
    for (u32 i = 0; i < count; ++i)
    {
        *to = *from++;
        to += 4;
    }
}

// Turns a picture into tiles of 8 * 4 pixels. The lines go through the locked
// cache, while the next ones are being read
void WiiVideoConsumer::CopyImage(const videodecoder::VideoFrame& source, videodecoder::VideoFrame& target)
{
    static CacheMutex s_mutex;
    s_mutex.Lock();

    u8* tiles[2][c_tileHeight * 2];
    u8* buffers[2][c_tileHeight * 2];
    u32 starts[2][c_tileHeight * 2];
    u8* cache = static_cast<u8*>(LCGetBase());
    for (u32 i = 0; i < 2; ++i)
    {
        for (u32 k = 0; k < c_tileHeight * 2; ++k)
        {
            buffers[i][k] = cache;
            starts[i][k] = 0;
            cache += c_bufferSize;
        }
    }
    LCEnable();
    for (s32 plane = 0; plane < 4; ++plane)
    {
        u8* from = source.m_data[plane];
        u8* to = target.m_data[plane];
        if (from && to)
        {
            u32 lineCount = source.m_format.m_planes[plane].m_width >> 5;
            u32 height = source.m_format.m_planes[plane].m_height;
            u32 stride = source.m_format.m_planes[plane].m_stride;
            u32 targetHeight = target.m_format.m_planes[plane].m_height;
            u32 targetStride = target.m_format.m_planes[plane].m_stride;
            u32 current = 0;
            for (u32 i = 0; i < c_tileHeight; ++i)
            {
                u8* line = from + i * stride;
                u8* start = reinterpret_cast<u8*>(u32(line) & ~(c_lineSize - 1));
                starts[0][c_tileHeight + i] = line - start;
                tiles[0][c_tileHeight + i] = start;
                u32 count = lineCount + (start != NULL);
                DCFlushRange(tiles[0][c_tileHeight + i], count * c_lineSize);
                LCLoadBlocks(buffers[0][c_tileHeight + i], tiles[0][c_tileHeight + i], count);
            }
            DCFlushRange(from, stride * height);
            DCInvalidateRange(to, targetStride * targetHeight);
            for (u32 y = 0; y < height; y += c_tileHeight)
            {
                u32 previous = current;
                u8** lines = tiles[previous];
                u32 offset = y * targetStride;
                lines[0] = to + offset;
                offset += targetStride;
                lines[1] = to + offset;
                offset += targetStride;
                lines[2] = to + offset;
                offset += targetStride;
                lines[3] = to + offset;
                current = !current;
                u32 next = y + c_tileHeight;
                for (u32 i = 0; i < c_tileHeight; ++i)
                {
                    u32 maximum;
                    do
                    {
                        maximum = y == 0 ? 3 : 7;
                    } while (LCQueueLength() > maximum);
                    if (next < height)
                    {
                        u8* line = from + stride * (next + i);
                        u8* start = reinterpret_cast<u8*>(u32(line) & ~(c_lineSize - 1));
                        tiles[current][c_tileHeight + i] = start;
                        starts[current][c_tileHeight + i] = line - start;
                        LCLoadBlocks(buffers[current][c_tileHeight + i], tiles[current][c_tileHeight + i],
                                     lineCount + (start != NULL));
                    }
                    const u8* line = buffers[previous][c_tileHeight + i] + starts[previous][c_tileHeight + i];
                    CopyLine(reinterpret_cast<f64*>(buffers[previous][0] + i * sizeof(f64)),
                             reinterpret_cast<const f64*>(line), lineCount);
                    line += lineCount * sizeof(f64);
                    CopyLine(reinterpret_cast<f64*>(buffers[previous][1] + i * sizeof(f64)),
                             reinterpret_cast<const f64*>(line), lineCount);
                    line += lineCount * sizeof(f64);
                    CopyLine(reinterpret_cast<f64*>(buffers[previous][2] + i * sizeof(f64)),
                             reinterpret_cast<const f64*>(line), lineCount);
                    line += lineCount * sizeof(f64);
                    CopyLine(reinterpret_cast<f64*>(buffers[previous][3] + i * sizeof(f64)),
                             reinterpret_cast<const f64*>(line), lineCount);
                }
                while (LCQueueLength() > 4)
                    ;
                for (u32 i = 0; i < c_tileHeight; ++i)
                    LCStoreBlocks(lines[i], buffers[previous][i], lineCount);
            }
            while (LCQueueLength() != 0)
                ;
        }
    }
    LCDisable();
    s_mutex.Unlock();
}

static inline void SleepMilliseconds(s64 x) { OSSleepTicks(OS_MSEC_TO_TICKS(x)); }

void WiiVideoConsumer::Update()
{
    VideoConsumer::Update();
    if (m_decoder && !m_isAtEnd && !m_hasLast)
    {
        // Waits for the decoder when there are too few pictures
        if (GetPictureCount(c_maxPictures) > c_wantedPictures && m_pictures.size() < c_wantedPictures)
            SleepMilliseconds((c_wantedPictures - m_pictures.size()) * 5);
    }
}

void WiiVideoConsumer::Draw()
{
    VideoPicture* last = m_picture;
    if (m_decoder)
    {
        ChoosePicture();
        if (m_picture || m_pictures.size() != 0)
        {
            if (last != m_picture)
            {
                TextureReference textures[4];
                textures[0] = m_picture->m_textures[0];
                textures[1] = m_picture->m_textures[2];
                textures[2] = m_picture->m_textures[1];
                textures[3] = m_texture;
                GetGfx()->DrawTextures(textures, 4);
            }
        }
    }
}

}  // namespace engine
