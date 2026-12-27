#ifndef VIDEODECODER_DECODER_WEBM_H
#define VIDEODECODER_DECODER_WEBM_H

#include "Consumer.h"
#include "Decoder.h"
#include "Decoder_WebM_Codec_vorbis.h"
#include "Decoder_WebM_Codec_vp8.h"
#include "Decoder_WebM_Parser.h"

namespace videodecoder {

// Plays a WebM video: VP8 pictures with Vorbis sound
class Decoder_WebM : public Decoder {
public:
    Decoder_WebM(Clock* clock, InStream* stream, const VideoClipInfo& info, const DecoderConfig* config);

    virtual ~Decoder_WebM() {}
    virtual void Open();
    virtual void Seek(double time);
    virtual void Resume();
    virtual void Pause();
    virtual void Shutdown();
    virtual void SetEndTime(double time);
    virtual void SetConsumer(Consumer* consumer);
    virtual void RemoveConsumer();
    virtual void Query(int what, const void* arg);
    virtual bool CanDecode();
    virtual void Decode();
    virtual void Update();
    virtual double GetPreloadTime() { return m_unk260; }
    virtual double Unk44() { return m_unk268; }
    virtual bool IsStarving() { return m_parser.IsStarving(); }

private:
    enum DecodeResult {
        DecodeResult_Shown,
        DecodeResult_DecodeFailed,
        DecodeResult_CopyFailed
    };

    bool InitParser();
    bool RetrieveVideoInfo();
    bool IsLastFrame(int frame) const;
    bool CanConsumeVideo();
    bool DecodeVideoFrame(double time);
    bool CanConsumeAudio();
    bool DecodeAudioPacket(double time, bool decode);
    DecodeResult DecodeAndShowFrame(double time, int frame, bool show);
    bool SkipToKeyframe(int step);
    void DoSeek(double time, bool notify);
    bool CopyFrameToImage(double time, int frame);
    void CopyFrameToAudioPacket(double time);
    void GetImageFormat(ImageFormat& format);
    void GetAudioFormat(AudioFormat& format);
    void GetPlaybackRange(PlaybackRange& range);

    int GetLoopFrames() const { return m_loopCount * m_clipFrames; }
    double GetLoopTime() const { return m_loopCount * m_duration; }

    Codec_VP8 m_video;
    Codec_Vorbis m_audio;
    Decoder_WebM_Parser m_parser;
    Consumer* m_consumer;
    bool m_bound;
    double m_unk260;
    double m_unk268;
    int m_endFrame;
    int m_seekTargetFrame;
    int m_pauseCount;
    const DecoderConfig* m_config;
};

}  // namespace videodecoder

#endif
