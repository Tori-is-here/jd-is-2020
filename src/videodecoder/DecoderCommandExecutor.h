#ifndef VIDEODECODER_DECODERCOMMANDEXECUTOR_H
#define VIDEODECODER_DECODERCOMMANDEXECUTOR_H

#include "Decoder.h"
#include "DecoderCommand.h"
#include "LLQueue.h"
#include "Memory.h"
#include "Thread.h"

#include <vector>

namespace videodecoder {

class DecoderCommandExecutor {
public:
    DecoderCommandExecutor(Decoder* decoder, unsigned int processor, int unk8, int priority);
    ~DecoderCommandExecutor();

    bool PushCommand(const DecoderCommand& command);
    bool IsFinished() const { return m_finished; }

private:
    static int ThreadMain(void* arg);

    void Run();
    void ProcessCommands();
    void CollectCommands();
    void ExecuteCommands();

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
