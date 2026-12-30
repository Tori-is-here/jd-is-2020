#ifndef VIDEODECODER_CLOCK_H
#define VIDEODECODER_CLOCK_H

namespace videodecoder {

// Tells the decoder how far the game is into the video
class Clock {
public:
    virtual void Release() = 0;
    virtual double GetTime() = 0;
    virtual ~Clock() {}
};

}  // namespace videodecoder

#endif
