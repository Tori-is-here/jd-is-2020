#ifndef ENGINE_VIDEO_FILE_ERROR_H
#define ENGINE_VIDEO_FILE_ERROR_H

#include "File.h"
#include "../videodecoder/InStream.h"

namespace engine {

// Turns the error of a file into one of the decoder
inline void SetError(videodecoder::DecoderError& to, const FileError& from)
{
    switch (from.m_code)
    {
    case FileError::Code_Unk1:
        to = videodecoder::DecoderError(videodecoder::DecoderError::Code_Unk3, from.m_detail);
        break;
    case FileError::Code_Unk2:
    case FileError::Code_Unk3:
        to = videodecoder::DecoderError(videodecoder::DecoderError::Code_Unk4, from.m_detail);
        break;
    case FileError::Code_None:
    case FileError::Code_Unk4:
        to = videodecoder::DecoderError();
        break;
    }
}

}  // namespace engine

#endif  // ENGINE_VIDEO_FILE_ERROR_H
