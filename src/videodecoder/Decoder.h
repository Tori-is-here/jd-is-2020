#ifndef VIDEODECODER_DECODER_H
#define VIDEODECODER_DECODER_H

namespace videodecoder {

class Clock;

enum DecoderState {
    DecoderState_Closed,
    DecoderState_Paused,
    DecoderState_Playing,
    DecoderState_Failed
};

class Decoder {
public:
    virtual ~Decoder() {}
    virtual void Open() = 0;
    virtual void SetTime(double time) = 0;
    virtual void Resume() = 0;
    virtual void Pause() = 0;
    virtual void Shutdown() = 0;
    virtual void Seek(double time) = 0;
    virtual void Unk24(int arg) = 0;
    virtual void Unk28() = 0;
    virtual void Unk2C(void* arg0, void* arg1) = 0;
    virtual bool CanDecode() = 0;
    virtual void Decode() = 0;
    virtual void Update() = 0;
    virtual void Unk3C() = 0;
    virtual double Unk40() = 0;
    virtual double Unk44() = 0;

    int GetState() const { return m_state; }

    Clock* m_clock;
    void* m_unk8;
    double m_unk10;
    double m_unk18;
    int m_unk20;
    int m_state;
};

}  // namespace videodecoder

#endif
