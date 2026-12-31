#ifndef ENGINE_IMAGE_H
#define ENGINE_IMAGE_H

#include "EngineTypes.h"

namespace engine {

struct ImageSize {
    ImageSize(u32 width, u32 height) : m_width(width), m_height(height) {}

    u32 m_width;
    u32 m_height;
};

// A picture of one of the usual formats, after it is decoded. The names are
// guesses
struct Image {
    u32 m_width;
    u32 m_height;
    void* m_data;
    u32 m_dataSize;
};

Image* ReadJpeg(const void* data, u32 size);
Image* ReadPng(const void* data, u32 size);
void DestroyImage(Image* x);

}  // namespace engine

#endif  // ENGINE_IMAGE_H
