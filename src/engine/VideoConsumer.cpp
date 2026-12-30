#include "VideoConsumer.h"

#include "Engine.h"
#include "FloatMath.h"
#include "GfxAdapter.h"
#include "Memory.h"
#include "ResourceKey.h"
#include "Texture.h"
#include "../videodecoder/Clock.h"

#include <algorithm>
#include <math.h>

namespace engine {

// Only one of its functions is known
class Object890 {
public:
    virtual void Unk08() = 0;
    virtual void Unk0C() = 0;
    virtual void Unk10() = 0;
    virtual void Unk14() = 0;
    virtual bbool Unk18() = 0;
};

extern Object890* g_unkD890;

VideoConsumerSettings::VideoConsumerSettings() : m_hasAlpha(0), m_audio(Audio_On) {}

VideoConsumer::VideoConsumer(const VideoConsumerSettings& settings)
    : m_decoder(NULL),
      m_clock(NULL),
      m_unk30(false),
      m_hasPictures(false),
      m_hasLast(false),
      m_isAtEnd(false),
      m_isDrawn(false),
      m_needsClear(true),
      m_unk36(true),
      m_isSeeking(false),
      m_seekIndex(0),
      m_format(c_noFormat),
      m_imageFormat(videodecoder::g_noImageFormat),
      m_picture(NULL),
      m_texture(NULL),
      m_settings(settings),
      m_audioFormat(videodecoder::g_noAudioFormat),
      m_sound(NULL),
      m_largestSoundCount(0),
      m_freeSounds(0)
{
    ++s_count;
    m_profiler.Init();
    SetProfiler(m_profiler.GetClient());
}

VideoConsumer::~VideoConsumer()
{
    DestroySound();
    m_profiler.OnClose();
}

bool VideoConsumer::IsBoundTo(videodecoder::Decoder* decoder)
{
    return m_decoder && m_decoder == decoder;
}

bool VideoConsumer::Unk10()
{
    return m_decoder != NULL;
}

bool VideoConsumer::WantsAudio()
{
    return m_settings.m_audio == VideoConsumerSettings::Audio_On;
}

void VideoConsumer::OnBind(const videodecoder::ImageFormat& imageFormat, int format,
                           const videodecoder::AudioFormat& audioFormat, videodecoder::Decoder* decoder,
                           videodecoder::Clock* clock, const videodecoder::PlaybackRange& range)
{
    m_clock = clock;
    m_range = range;
    m_isAtEnd = false;
    m_isDrawn = false;
    if (m_format != format || m_imageFormat != imageFormat)
    {
        DestroyTexture();
        m_format = format;
        m_imageFormat = imageFormat;
        CreateTexture(m_imageFormat.m_planes[0].m_width, m_imageFormat.m_planes[0].m_height);
    }
    if (m_audioFormat != audioFormat)
    {
        DestroySound();
        m_audioFormat = audioFormat;
        CreateSound();
    }
    StartSound();
    m_decoder = decoder;
    m_profiler.OnBind();
}

void VideoConsumer::OnUnbind()
{
    m_clock = NULL;
    m_decoder = NULL;
    m_error.Clear();
    FlushPictures();
    FlushUnusedPictures();
    FlushSound();
    FlushUnusedSound();
    ReleasePictures(1);
    DestroySound();
    m_format = c_noFormat;
}

void VideoConsumer::AddPicture(VideoPicture* picture)
{
    for (s32 i = 0; i < VideoPicture::c_textureCount; ++i)
    {
        if (picture->m_textures[i].Get() != TextureReference::c_none.Get())
        {
            LockedTexture locked;
            GetGfx()->LockTexture(picture->m_textures[i].Get(), locked, 0);
            videodecoder::VideoFrame& frame = *picture;
            frame.m_data[i] = static_cast<u8*>(locked.m_data);
            frame.m_format.m_planes[i].m_stride = locked.m_stride;
        }
    }
    if (!IsFreeVideoFull())
        PushFreeVideo(*picture);
}

inline VideoPicture* VideoConsumer::PopPicture()
{
    if (!IsVideoEmpty())
    {
        videodecoder::VideoFrame frame = videodecoder::VideoFrame(PopVideo());
        VideoPicture* picture = reinterpret_cast<VideoPicture*>(frame.m_unk4C);
        static_cast<videodecoder::VideoFrame&>(*picture) = frame;
        for (s32 i = 0; i < VideoPicture::c_textureCount; ++i)
        {
            if (picture->m_data[i])
            {
                GetGfx()->UnlockTexture(picture->m_textures[i].Get());
                picture->m_data[i] = NULL;
            }
        }
        return picture;
    }
    return NULL;
}

void VideoConsumer::FlushPictures()
{
    for (VideoPicture* picture = PopPicture(); picture; picture = PopPicture())
        m_unusedPictures.push_back(picture);
}

void VideoConsumer::FlushUnusedPictures()
{
    while (!IsFreeVideoEmpty())
    {
        videodecoder::VideoFrame frame = videodecoder::VideoFrame(PopFreeVideo());
        VideoPicture* picture = reinterpret_cast<VideoPicture*>(frame.m_unk4C);
        for (s32 i = 0; i < VideoPicture::c_textureCount; ++i)
        {
            if (picture->m_data[i])
            {
                GetGfx()->UnlockTexture(picture->m_textures[i].Get());
                picture->m_data[i] = NULL;
            }
        }
        m_unusedPictures.push_back(picture);
    }
}

bbool VideoConsumer::CreatePicture(VideoPicture* picture)
{
    FillMemory(picture, 0, sizeof(videodecoder::VideoFrame));
    switch (m_format)
    {
        case Format_Unk0:
            if (!CreatePlane(picture, m_imageFormat.m_planes[0].m_width, m_imageFormat.m_planes[0].m_height, m_format, 0))
                return 0;
            break;
        case Format_Unk1:
            if (!CreatePlane(picture, m_imageFormat.m_planes[0].m_width, m_imageFormat.m_planes[0].m_height, m_format, 0))
                return 0;
            break;
        case Format_Unk6:
            if (!CreatePlane(picture, m_imageFormat.m_planes[3].m_width, m_imageFormat.m_planes[3].m_height, m_format, 3))
                return 0;
            // fall through
        case Format_Unk5:
            if (!CreatePlane(picture, m_imageFormat.m_planes[0].m_width, m_imageFormat.m_planes[0].m_height, m_format, 0))
                return 0;
            if (!CreatePlane(picture, m_imageFormat.m_planes[2].m_width, m_imageFormat.m_planes[2].m_height, m_format, 2))
                return 0;
            if (!CreatePlane(picture, m_imageFormat.m_planes[1].m_width, m_imageFormat.m_planes[1].m_height, m_format, 1))
                return 0;
            break;
    }
    picture->m_unk4C = reinterpret_cast<int>(picture);
    return 1;
}

bbool VideoConsumer::CreatePlane(VideoPicture* picture, s32 width, s32 height, s32 format, s32 plane)
{
    u32 textureFormat;
    switch (format)
    {
        case Format_Unk1:
            textureFormat = 1;
            break;
        case Format_Unk5:
        case Format_Unk6:
            textureFormat = 10;
            break;
        default:
            return 0;
    }
    picture->m_textures[plane] = GetUnk314()->Acquire(0, ResourceKey());
    Texture* texture = picture->m_textures[plane].Get();
    GetGfx()->CreateTextureMemory(texture, width, height, 1, textureFormat, 0, 1);
    videodecoder::ImagePlane& target = picture->m_format.m_planes[plane];
    target.m_stride = 0;
    target.m_width = texture->GetWidth();
    target.m_height = texture->GetHeight();
    return 1;
}

void VideoConsumer::DestroyPicture(VideoPicture* picture)
{
    for (s32 i = 0; i < VideoPicture::c_textureCount; ++i)
    {
        TextureReference reference = picture->m_textures[i];
        Texture* texture = reference.Get();
        if (texture != TextureReference::c_none.Get() && texture)
        {
            GetGfx()->DestroyTextureMemory(texture);
            GetUnk314()->Release(texture);
        }
    }
}

u32 VideoConsumer::GetPictureCount(u32 max)
{
    if (0.0 == m_range.m_duration || m_range.m_looping)
        return max;
    f64 time = m_clock->GetTime();
    f64 framesPerSecond = m_range.m_framesPerSecond;
    f64 wanted = framesPerSecond * (time - m_range.m_start + max / framesPerSecond);
    f64 left = -framesPerSecond * (time - (m_range.m_start + m_range.m_duration));
    u32 count = Min(f32(max), Max(Min(f32(wanted), f32(left)), 0.0f));
    if (m_isSeeking && count == 0)
    {
        u32 needed = (m_picture ? 2 : 1) + m_pictures.size();
        return Min(max, needed);
    }
    if (GetConfig()->m_capture.m_enabled && !m_hasPictures && count == 0)
        count = 1;
    return count;
}

VideoPicture* VideoConsumer::TakePicture()
{
    VideoPicture* picture = NULL;
    if (!m_unusedPictures.empty())
    {
        picture = m_unusedPictures.front();
        m_unusedPictures.pop_front();
    }
    return picture;
}

void VideoConsumer::ReleasePictures(bbool all)
{
    if (m_picture && all)
    {
        m_unusedPictures.push_back(m_picture);
        m_picture = NULL;
    }
    for (Pictures::iterator i = m_pictures.begin(); i != m_pictures.end(); ++i)
    {
        VideoPicture* picture = i->second;
        m_unusedPictures.push_back(picture);
    }
    m_pictures.clear();
}

inline s32 VideoConsumer::GetPixelSize(s32 plane) const
{
    switch (m_format)
    {
        case Format_Unk5:
        case Format_Unk6:
        case Format_Unk7:
            return 1;
        case Format_Unk9:
            return 2;
        case Format_Unk8:
            if (plane == 1)
                return 2;
            else
                return 1;
        default:
            return 4;
    }
}

static inline s32 GetSmallerSize(s32 a, s32 b)
{
    return GetSmaller(a, b);
}

void VideoConsumer::CopyImage(const videodecoder::VideoFrame& source, videodecoder::VideoFrame& target)
{
    for (s32 i = 0; i < 4; ++i)
    {
        const videodecoder::ImagePlane& sourcePlane = source.m_format.m_planes[i];
        const videodecoder::ImagePlane& targetPlane = target.m_format.m_planes[i];
        if (source.m_data[i] && target.m_data[i])
        {
            s32 width = GetSmallerSize(sourcePlane.m_width, targetPlane.m_width);
            s32 height = GetSmallerSize(sourcePlane.m_height, targetPlane.m_height);
            s32 pixelSize = GetPixelSize(i);
            s32 size = pixelSize * width;
            for (s32 y = 0; y < height; ++y)
            {
                memcpy(target.m_data[i] + targetPlane.m_stride * y,
                       source.m_data[i] + sourcePlane.m_stride * y, size);
            }
        }
    }
}

int VideoConsumer::CopyAudio(const videodecoder::AudioFrame& source, videodecoder::AudioFrame& target)
{
    target.m_samples = NULL;
    target.m_sampleCount = 0;
    target.m_sampleOffset = 0;
    if (m_sound)
        target.m_sampleCount = m_sound->Write(source.m_samples, source.m_sampleCount);
    return source.m_sampleCount;
}

void VideoConsumer::ChoosePicture()
{
    if (m_pictures.empty())
        return;
    f64 time = m_clock->GetTime();
    Pictures::iterator next = m_pictures.lower_bound(time);
    if (next != m_pictures.begin())
        --next;
    for (Pictures::iterator i = m_pictures.begin(); i != next; ++i)
    {
        VideoPicture* picture = i->second;
        m_unusedPictures.push_back(picture);
    }
    m_pictures.erase(m_pictures.begin(), next);
    if (!m_picture)
    {
        m_picture = m_pictures.begin()->second;
        m_pictures.erase(m_pictures.begin());
    }
    f64 distance = m_picture->m_time - time;
    bool isNearer = true;
    while (isNearer && !m_pictures.empty())
    {
        VideoPicture* picture = m_pictures.begin()->second;
        f64 nextDistance = picture->m_time - time;
        isNearer = fabs(distance) >= fabs(nextDistance);
        if (isNearer)
        {
            distance = nextDistance;
            m_unusedPictures.push_back(m_picture);
            m_picture = picture;
            m_pictures.erase(m_pictures.begin());
        }
    }
}

void VideoConsumer::Update()
{
    ProcessCommands();
    if (m_decoder)
    {
        do
        {
            for (VideoPicture* picture = PopPicture(); picture; picture = PopPicture())
            {
                if (!m_range.m_looping && picture->m_time >= m_range.m_start + m_range.m_duration - 0.25)
                    m_hasLast = true;
                if (m_isSeeking && picture->m_index == m_seekIndex)
                    EndSeek();
                if (!m_pictures.insert(Pictures::value_type(picture->m_time, picture)).second)
                    m_unusedPictures.push_back(picture);
            }
        } while (g_unkD890->Unk18() && m_pictures.empty() && !m_hasLast && m_clock->GetTime() >= 0.0);
        if (m_sound)
            UpdateSound();
    }
    else if (m_isSeeking)
        EndSeek();
    if (m_clock)
        m_isAtEnd = !m_range.m_looping && m_clock->GetTime() >= m_range.m_duration;
    UpdateProfiler();
    EndProfiler();
}

void VideoConsumer::Draw()
{
    VideoPicture* previous = m_picture;
    if (m_decoder)
    {
        if (m_needsClear)
        {
            m_needsClear = false;
            void* target = BeginDraw();
            GetGfx()->Clear(1, 0.0f, 0.0f, 0.0f, 1.0f);
            EndDraw(target);
        }
        if (!m_isSeeking)
            ChoosePicture();
        if ((m_picture || !m_pictures.empty()) && previous != m_picture)
        {
            void* target = BeginDraw();
            f32 alpha = 1.0f;
            GetGfx()->Unk60(0);
            GetGfx()->EnableDepthWrite(0);
            GetGfx()->EnableAlphaTest(0);
            GetGfx()->UnkB8();
            if (alpha >= 0.999f)
                GetGfx()->SetBlending(1);
            else
                GetGfx()->SetBlending(2);
            TextureReference textures[4] = {m_picture->m_textures[0], m_picture->m_textures[2], m_picture->m_textures[1],
                                            m_picture->m_textures[0]};
            u32 count = 3 + (m_settings.m_hasAlpha != 0);
            if (count == 4)
            {
                GetGfx()->Unk29C(0);
                GetGfx()->Clear(1, 0.0f, 0.0f, 0.0f, 0.0f);
                GetGfx()->Unk80(1, 1);
                GetGfx()->SetBlending(1);
            }
            else
                GetGfx()->Clear(1, 0.0f, 0.0f, 0.0f, 1.0f);
            GetGfx()->DrawTextures(textures, count);
            GetGfx()->Unk80(1, 0);
            EndDraw(target);
            m_isDrawn = true;
        }
    }
}

void VideoConsumer::OnSeek(int index)
{
    if (index != -1)
    {
        if (!m_picture || (m_picture && m_picture->m_index != index))
        {
            ReleasePictures(0);
            m_hasLast = false;
            m_isSeeking = true;
            m_seekIndex = index;
        }
        else
            EndSeek();
    }
    else
        EndSeek();
}

void VideoConsumer::OnQuery(int what, const void* arg)
{
    switch (what)
    {
        case 1:
            m_unk30 = true;
            break;
        case 2:
            m_error = String8(static_cast<const char*>(arg));
            m_profiler.SetName(m_error);
            break;
    }
}

bbool VideoConsumer::IsReady() const
{
    bool isSoundReady = true;
    bool isPlaying = m_sound && m_sound->IsReady();
    if (!isPlaying && m_sound)
        isSoundReady = false;
    bool hasPictures = GetConfig()->m_capture.m_enabled ? m_hasPictures : true;
    return m_unk30 && hasPictures && isSoundReady;
}

Path VideoConsumer::GetTexturePath() const
{
    String8 text;
    text.SetFormat("PleoTextureDyn/%s", m_settings.m_name.CStr());
    return Path(text, 0);
}

void VideoConsumer::UpdateProfiler()
{
    m_profiler.SetPictures(!m_hasLast, m_pictures.size());
}

void VideoConsumer::EndProfiler()
{
    m_profiler.Update();
}

void VideoConsumer::CreateSound()
{
    if (m_audioFormat != videodecoder::g_noAudioFormat && WantsAudio() && m_audioFormat.m_present == 1 &&
        m_audioFormat.m_channels == 2)
    {
        m_sound = new (MemoryId_Sound) VideoSound;
        m_sound->Open(m_audioFormat.m_sampleRate, m_settings.m_soundType);
    }
}

void VideoConsumer::DestroySound()
{
    if (m_sound)
    {
        m_sound->Close();
        delete m_sound;
        m_sound = NULL;
    }
}

void VideoConsumer::StartSound()
{
    videodecoder::AudioFrame frame;
    FillMemory(&frame, 0, sizeof(frame));
    for (m_freeSounds = 0; m_freeSounds < c_soundCount; ++m_freeSounds)
    {
        if (!IsFreeAudioFull())
            PushFreeAudio(frame);
    }
    m_soundCounts.Reserve(c_soundCount);
}

void VideoConsumer::FlushSound()
{
    while (!IsAudioEmpty())
    {
        PopAudio();
        --m_freeSounds;
    }
}

void VideoConsumer::FlushUnusedSound()
{
    while (!IsFreeAudioEmpty())
    {
        PopFreeAudio();
        --m_freeSounds;
    }
}

void VideoConsumer::UpdateSound()
{
    s32 missing;
    while (!IsAudioEmpty())
    {
        videodecoder::AudioFrame frame = videodecoder::AudioFrame(PopAudio());
        m_soundCounts.push_back(frame.m_sampleCount);
        --m_freeSounds;
        s32 sampleCount = frame.m_sampleCount;
        m_largestSoundCount = GetLarger(m_largestSoundCount, sampleCount);
    }
    m_sound->AddSamples(m_soundCounts);
    m_soundCounts.clear();
    missing = c_soundCount - m_freeSounds;
    if (missing > 0)
    {
        s32 room = m_sound->GetUsed() / m_largestSoundCount - m_freeSounds;
        s32 count = GetSmaller(missing, room);
        if (count > 0)
        {
            videodecoder::AudioFrame frame;
            FillMemory(&frame, 0, sizeof(frame));
            while (!IsFreeAudioFull() && count > 0)
            {
                PushFreeAudio(frame);
                --count;
                ++m_freeSounds;
            }
        }
    }
}

void VideoConsumer::Unk31E0A8()
{
    if (m_sound)
        m_sound->Unk35C77C();
}

void VideoConsumer::Unk31E0BC()
{
    if (m_sound)
        m_sound->Unk35C790();
}

void VideoConsumer::PauseSound()
{
    if (m_sound)
        m_sound->Pause();
}

void VideoConsumer::ResumeSound()
{
    if (m_sound)
        m_sound->Resume();
}

u32 VideoConsumer::s_count;

}  // namespace engine
