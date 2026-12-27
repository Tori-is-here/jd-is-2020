#ifndef VIDEODECODER_INSTREAM_H
#define VIDEODECODER_INSTREAM_H

namespace videodecoder {

// Where a decoder gets a video's data from
class InStream {
public:
    virtual void Release() = 0;
    virtual int Unk0C() = 0;
    virtual void Unk10() = 0;
    virtual int Unk14() = 0;
    virtual unsigned long long Unk18() = 0;
    virtual int Unk1C() = 0;
    virtual int Unk20() = 0;
    virtual const char* GetName() = 0;
    virtual int Unk28() = 0;
    virtual int Unk2C() = 0;
    virtual int Unk30() = 0;
    virtual void Unk34() = 0;
    virtual bool Unk38() = 0;
    virtual unsigned long long Unk3C() = 0;
    virtual int Unk40() = 0;
    virtual int Unk44() = 0;
    virtual bool Unk48() = 0;
    virtual void Unk4C(int* result) const = 0;

protected:
    virtual ~InStream() {}
};

class InStreamFactory {
public:
    virtual void Unk08() = 0;
    virtual void Unk0C() = 0;
    virtual InStream* CreateInStream(const char* url) = 0;
};

}  // namespace videodecoder

#endif
