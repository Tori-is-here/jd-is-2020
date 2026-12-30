#ifndef ENGINE_VIDEO_CONSUMER_H
#define ENGINE_VIDEO_CONSUMER_H

#include "String8.h"
#include "StringId.h"
#include "TextureReference.h"
#include "Vector.h"
#include "VideoProfiler.h"
#include "../videodecoder/Consumer.h"

#include <deque>

namespace engine {

class VideoConsumer;
class VideoSound;

// The names in this file are guesses

// A picture of a video, in textures
struct VideoPicture : videodecoder::VideoFrame {
    TextureReference m_textures[4];
    VideoConsumer* m_consumer;  // which is using it
};

// The part that shows the pictures of a video and plays its sound
class VideoConsumer : public videodecoder::Consumer {
public:
    // When there is no picture
    static const s32 c_noFormat = 10;

    virtual ~VideoConsumer();
    virtual bool IsBoundTo(videodecoder::Decoder* decoder);
    virtual bool Unk10();
    virtual bool WantsAudio();
    virtual int CopyAudio(const videodecoder::AudioFrame& source, videodecoder::AudioFrame& target);

protected:
    virtual void OnBind(const videodecoder::ImageFormat& imageFormat, int unk30,
                        const videodecoder::AudioFormat& audioFormat, videodecoder::Decoder* decoder,
                        videodecoder::Clock* clock, const videodecoder::PlaybackRange& range);
    virtual void OnUnbind();
    virtual void OnSeek(int position);
    virtual void OnQuery(int what, const void* arg);

public:
    virtual void Update() = 0;
    virtual void Draw() = 0;
    virtual void CreateMaterial() = 0;
    virtual void DestroyMaterial() = 0;

    bbool CreatePicture(VideoPicture* picture);
    void DestroyPicture(VideoPicture* picture);
    void AddPicture(VideoPicture* picture);
    // One that isn't used anymore, if there is one
    VideoPicture* TakePicture();
    // Of max, how many it needs now
    u32 GetPictureCount(u32 max);
    void ReleasePictures(bbool all);
    void PauseSound();
    void ResumeSound();

    s32 GetFormat() const { return m_format; }
    TextureReference GetMaterial() const { return m_material; }
    void SetHasPictures() { m_hasPictures = true; }

protected:
    videodecoder::Decoder* m_decoder;
    videodecoder::Clock* m_clock;
    videodecoder::PlaybackRange m_range;
    bool m_unk30;
    bool m_hasPictures;
    bool m_unk32;
    bool m_unk33;
    bool m_unk34;
    bool m_unk35;
    bool m_unk36;
    bool m_unk37;
    u32 m_unk38;
    String8 m_unk3C;
    s32 m_format;
    videodecoder::ImageFormat m_imageFormat;
    VideoPicture* m_picture;  // on the screen
    u32 m_pictures[3];  // a std::map with the next ones, by time
    std::deque<VideoPicture*> m_unusedPictures;
    TextureReference m_material;
    StringId m_unkA8;
    String8 m_unkAC;
    s32 m_unkB8;
    s32 m_unkBC;
    VideoProfiler m_profiler;
    videodecoder::AudioFormat m_audioFormat;
    VideoSound* m_sound;
    Vector<s32> m_unkD4;
    s32 m_unkE0;
    s32 m_unkE4;
};

}  // namespace engine

#endif  // ENGINE_VIDEO_CONSUMER_H
