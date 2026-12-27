#ifndef VIDEODECODER_DECODERCOMMANDEXECUTOR_H
#define VIDEODECODER_DECODERCOMMANDEXECUTOR_H

#include "Decoder.h"
#include "LLQueue.h"
#include "Memory.h"
#include "Thread.h"

#include <vector>

namespace videodecoder {

struct DecoderHandle {
    static DecoderHandle Invalid()
    {
        DecoderHandle handle;
        handle.m_unk0 = 0;
        handle.m_unk4 = 0;
        return handle;
    }

    int m_unk0;
    int m_unk4;
};

enum DecoderCommandType {
    DecoderCommand_None = -1,
    DecoderCommand_Open,
    DecoderCommand_SetTime,
    DecoderCommand_Resume,
    DecoderCommand_Pause,
    DecoderCommand_Shutdown,
    DecoderCommand_Seek,
    DecoderCommand_Quit,
    DecoderCommand_Unk7,
    DecoderCommand_Unk8,
    DecoderCommand_Unk9
};

// A request from the game to a decoder, which runs on a thread of its own
struct DecoderCommand {
    DecoderCommand() : m_type(DecoderCommand_None), m_decoder(DecoderHandle::Invalid()), m_unk10(0.0) {}

    int m_type;
    DecoderHandle m_decoder;
    double m_unk10;
    union {
        double m_time;
        int m_int;
        void* m_ptr[2];
    } m_arg;
};

class DecoderCommandExecutor {
public:
    DecoderCommandExecutor(Decoder* decoder, unsigned int priority, int unk8, int unkC);
    ~DecoderCommandExecutor();

    bool PushCommand(const DecoderCommand& command);

private:
    static int ThreadMain(void* arg);

    void Run();
    void ProcessCommands();
    void CollectCommands();
    void ExecuteCommands();

    typedef std::vector<DecoderCommand, Allocator<DecoderCommand> > CommandList;

    LLQueue<DecoderCommand, 32> m_queue;
    CommandList m_commands;
    Decoder* m_decoder;
    Clock* m_clock;
    Thread* m_thread;
    bool m_quit;
    bool m_finished;
};

}  // namespace videodecoder

#endif
