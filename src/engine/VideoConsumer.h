#ifndef ENGINE_VIDEO_CONSUMER_H
#define ENGINE_VIDEO_CONSUMER_H

#include "Path.h"
#include "String8.h"
#include "StringId.h"
#include "TextureReference.h"
#include "Vector.h"
#include "VideoProfiler.h"
#include "../videodecoder/Consumer.h"

#include <deque>
#include <map>

namespace engine {

class VideoConsumer;

// The names in this file are guesses

// Plays the sound of a video
class VideoSound {
public:
    VideoSound();
    virtual ~VideoSound();

    void Open(u32 sampleRate, StringId type);
    void Close();
    void Unk35C77C();
    void Unk35C790();
    void Pause();
    void Resume();
    void AddSamples(Vector<s32>& counts);
    s32 Write(f32** samples, s32 count);

    bool IsReady() const { return m_isReady; }
    s32 GetUsed() const { return m_unk38 - m_unk40; }

private:
    u8 m_unk4[0x2C];
    void* m_voice;
    u32 m_unk34;
    s32 m_unk38;
    s32 m_unk3C;
    s32 m_unk40;
    bool m_unk44;
    bool m_isReady;
    u8 m_unk46[0x1A];
};

// A picture of a video, in textures
struct VideoPicture : videodecoder::VideoFrame {
    static const s32 c_textureCount = 4;

    TextureReference m_textures[c_textureCount];
    VideoConsumer* m_consumer;  // which is using it
};

// How to show a video
struct VideoConsumerSettings {
    enum Audio {
        Audio_On = 1
    };

    VideoConsumerSettings();

    bbool m_hasAlpha;
    String8 m_name;
    s32 m_audio;
    StringId m_soundType;
};

// The part that shows the pictures of a video and plays its sound
class VideoConsumer : public videodecoder::Consumer {
public:
    // When there is no picture
    static const s32 c_noFormat = 10;

    enum Format {
        Format_Unk0 = 0,
        Format_Unk1 = 1,
        Format_Unk5 = 5,
        Format_Unk6 = 6,
        Format_Unk7 = 7,
        Format_Unk8 = 8,
        Format_Unk9 = 9
    };

    VideoConsumer(const VideoConsumerSettings& settings);
    virtual ~VideoConsumer();
    virtual bool IsBoundTo(videodecoder::Decoder* decoder);
    virtual bool Unk10();
    virtual bool WantsAudio();
    virtual void CopyImage(const videodecoder::VideoFrame& source, videodecoder::VideoFrame& target);
    virtual int CopyAudio(const videodecoder::AudioFrame& source, videodecoder::AudioFrame& target);

protected:
    virtual void OnBind(const videodecoder::ImageFormat& imageFormat, int unk30,
                        const videodecoder::AudioFormat& audioFormat, videodecoder::Decoder* decoder,
                        videodecoder::Clock* clock, const videodecoder::PlaybackRange& range);
    virtual void OnUnbind();
    virtual void OnSeek(int position);
    virtual void OnQuery(int what, const void* arg);

public:
    virtual void Update();
    virtual void Draw();

protected:
    // The texture that shows the video
    virtual void CreateTexture(s32 width, s32 height) = 0;
    virtual void DestroyTexture() = 0;
    // Draw into it from now on, and no longer
    virtual void* BeginDraw() = 0;
    virtual void EndDraw(void* previous) = 0;

public:

    bbool CreatePicture(VideoPicture* picture);
    void DestroyPicture(VideoPicture* picture);
    void AddPicture(VideoPicture* picture);
    // One that isn't used anymore, if there is one
    VideoPicture* TakePicture();
    // Of max, how many it needs now
    u32 GetPictureCount(u32 max);
    void ReleasePictures(bbool all);
    bbool IsReady() const;
    void Unk31E0A8();
    void Unk31E0BC();
    void PauseSound();
    void ResumeSound();

    s32 GetFormat() const { return m_format; }
    TextureReference GetTexture() const { return m_texture; }
    void SetHasPictures() { m_hasPictures = true; }
    bool IsAtEnd() const { return m_isAtEnd; }
    void StartSeek() { m_unk36 = false; }
    bool IsSeekDone() const { return m_unk36; }

protected:
    static const s32 c_soundCount = 32;

    typedef std::map<f64, VideoPicture*> Pictures;

    void FlushPictures();
    void FlushUnusedPictures();
    bbool CreatePlane(VideoPicture* picture, s32 width, s32 height, s32 format, s32 plane);
    void ChoosePicture();
    Path GetTexturePath() const;
    void UpdateProfiler();
    void EndProfiler();
    void CreateSound();
    void DestroySound();
    void StartSound();
    void FlushSound();
    void FlushUnusedSound();
    void UpdateSound();
    // One that the decoder has finished, if there is one
    VideoPicture* PopPicture();
    s32 GetPixelSize(s32 plane) const;
    void EndSeek()
    {
        m_isSeeking = false;
        m_unk36 = true;
    }

    videodecoder::Decoder* m_decoder;
    videodecoder::Clock* m_clock;
    videodecoder::PlaybackRange m_range;
    bool m_unk30;
    bool m_hasPictures;
    bool m_hasLast;  // it has the last picture of the video
    bool m_isAtEnd;
    bool m_isDrawn;
    bool m_needsClear;
    bool m_unk36;
    bool m_isSeeking;
    s32 m_seekIndex;
    String8 m_error;
    s32 m_format;
    videodecoder::ImageFormat m_imageFormat;
    VideoPicture* m_picture;  // on the screen
    Pictures m_pictures;  // the next ones, by time
    std::deque<VideoPicture*> m_unusedPictures;
    TextureReference m_texture;
    VideoConsumerSettings m_settings;
    VideoProfiler m_profiler;
    videodecoder::AudioFormat m_audioFormat;
    VideoSound* m_sound;
    Vector<s32> m_soundCounts;
    s32 m_largestSoundCount;
    s32 m_freeSounds;

    static u32 s_count;
};

VideoConsumer* CreateVideoConsumer(const VideoConsumerSettings& settings);
void DestroyVideoConsumer(VideoConsumer* x);

}  // namespace engine

#endif  // ENGINE_VIDEO_CONSUMER_H
