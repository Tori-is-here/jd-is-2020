#ifndef VIDEODECODER_DECODERCOMMAND_H
#define VIDEODECODER_DECODERCOMMAND_H

#include "DecoderHandle.h"
#include "Memory.h"

#include <vector>

namespace videodecoder {

class Consumer;

enum DecoderCommandType {
    DecoderCommand_None = -1,
    DecoderCommand_Open,
    DecoderCommand_Seek,
    DecoderCommand_Resume,
    DecoderCommand_Pause,
    DecoderCommand_Shutdown,
    DecoderCommand_SetEndTime,
    DecoderCommand_Quit,
    DecoderCommand_SetConsumer,
    DecoderCommand_RemoveConsumer,
    DecoderCommand_Query
};

// A request from the game to a decoder, which runs on a thread of its own
struct DecoderCommand {
    DecoderCommand() : m_type(DecoderCommand_None), m_decoder(DecoderHandle::Invalid()), m_unk10(0.0) {}
    DecoderCommand(int type, DecoderHandle decoder, double unk10 = 0.0, double time = 0.0)
        : m_type(type), m_decoder(decoder), m_unk10(unk10)
    {
        m_arg.m_time = time;
    }

    DecoderCommand(int type, DecoderHandle decoder, double unk10, Consumer* consumer)
        : m_type(type), m_decoder(decoder), m_unk10(unk10)
    {
        m_arg.m_query.m_arg = NULL;
        m_arg.m_consumer = consumer;
    }
    DecoderCommand(int type, DecoderHandle decoder, double unk10, int what, const void* arg)
        : m_type(type), m_decoder(decoder), m_unk10(unk10)
    {
        m_arg.m_query.m_what = what;
        m_arg.m_query.m_arg = arg;
    }

    int m_type;
    DecoderHandle m_decoder;
    double m_unk10;
    union {
        double m_time;
        Consumer* m_consumer;
        struct {
            int m_what;
            const void* m_arg;
        } m_query;
    } m_arg;
};

typedef std::vector<DecoderCommand, Allocator<DecoderCommand> > CommandList;

}  // namespace videodecoder

#endif
