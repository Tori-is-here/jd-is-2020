#ifndef VIDEODECODER_INSTREAMCREATOR_MPD_H
#define VIDEODECODER_INSTREAMCREATOR_MPD_H

#include "InStream.h"

namespace videodecoder {

class MPD;

class InStreamCreator_MPD : public InStreamCreator {
public:
    InStreamCreator_MPD(MPD* mpd) : m_mpd(mpd) {}
    virtual InStream* Create();
    virtual InStream* CreateInStream(const char* url) = 0;

private:
    MPD* m_mpd;
};

}  // namespace videodecoder

#endif
