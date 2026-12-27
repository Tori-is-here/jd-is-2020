#ifndef VIDEODECODER_DECODERCOMMANDEXECUTOR_H
#define VIDEODECODER_DECODERCOMMANDEXECUTOR_H

#include "Decoder.h"
#include "LLQueue.h"
#include "Memory.h"
#include "Thread.h"

#include <vector>

namespace videodecoder {

struct VideoClip {
    int m_unk0;
    int m_unk4;
    int m_unk8;
    unsigned int m_priority;
    int m_unk10;
};

struct DecoderHandle {
    static DecoderHandle Invalid()
    {
        DecoderHandle handle;
        handle.m_clip = NULL;
        handle.m_id = 0;
        return handle;
    }

    VideoClip* m_clip;
    unsigned int m_id;
};

inline const VideoClip* GetVideoClip(DecoderHandle handle) { return handle.m_clip; }

inline bool operator==(DecoderHandle a, DecoderHandle b) { return a.m_clip == b.m_clip && a.m_id == b.m_id; }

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

class DecoderCommandExecutor {
public:
    DecoderCommandExecutor(Decoder* decoder, unsigned int priority, int unk8, int unkC);
    ~DecoderCommandExecutor();

    bool PushCommand(const DecoderCommand& command);
    bool IsFinished() const { return m_finished; }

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
