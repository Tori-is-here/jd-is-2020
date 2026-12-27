#ifndef VIDEODECODER_INSTREAMCREATOR_MPD_H
#define VIDEODECODER_INSTREAMCREATOR_MPD_H

#include "InStream.h"

namespace videodecoder {

class MPD;

class InStreamCreator_MPD : public InStreamCreator {
public:
    virtual InStream* Create();

private:
    MPD* m_mpd;
};

}  // namespace videodecoder

#endif
