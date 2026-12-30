#ifndef ENGINE_VIDEO_CHANNEL_H
#define ENGINE_VIDEO_CHANNEL_H

#include "VideoConsumer.h"

namespace engine {

class VideoTextures;

// Shows one of its videos at a time. The videos share its pictures. The names
// are guesses
class VideoChannel {
public:
    VideoChannel(StringId id);
    ~VideoChannel();

    void Add(VideoConsumer* x);
    void Remove(VideoConsumer* x);
    void Show(VideoConsumer* x, VideoTextures* textures);
    void Hide(VideoConsumer* x, VideoTextures* textures);
    void Draw();
    void Update(f32 time);

    const StringId& GetId() const { return m_id; }
    bbool IsShown(VideoConsumer* x) const { return m_shown && m_shown == x; }
    bbool IsEmpty() const { return m_consumers.size() == 0; }

private:
    static const s32 c_pictureCount = 8;

    void AddUnused(VideoPicture* picture)
    {
        picture->m_consumer = NULL;
        m_unusedPictures.push_back(picture);
    }
    void CreatePictures(VideoConsumer* x)
    {
        for (s32 j = 0; j < c_pictureCount; ++j)
        {
            if (!x->CreatePicture(&m_pictures[j]))
                break;
            AddUnused(&m_pictures[j]);
        }
    }
    void DestroyPictures(VideoConsumer* x);
    // Who should get the next picture
    VideoConsumer* FindConsumer();

    StringId m_id;
    Vector<VideoConsumer*> m_consumers;
    VideoConsumer* m_shown;
    s32 m_format;  // of the pictures
    VideoPicture m_pictures[c_pictureCount];
    std::deque<VideoPicture*> m_unusedPictures;
};

}  // namespace engine

#endif  // ENGINE_VIDEO_CHANNEL_H
