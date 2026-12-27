#ifndef VIDEODECODER_CONSUMER_H
#define VIDEODECODER_CONSUMER_H

#include "LLQueue.h"

#include <stddef.h>

namespace videodecoder {

// Where the parts of a picture go
struct FrameBuffers {
    void* m_unk0[12];
};

struct FrameSize {
    int m_unk0;
    int m_unk4;
    int m_unk8;
};

extern const FrameBuffers g_noFrameBuffers;
extern const FrameSize g_noFrameSize;

struct PlaybackRange {
    PlaybackRange() { Set(0.0, 0.0, 0.0, false); }

    void Set(double unk0, double unk8, double unk10, bool unk18)
    {
        m_unk0 = unk0;
        m_unk8 = unk8;
        m_unk10 = unk10;
        m_unk18 = unk18;
    }

    double m_unk0;
    double m_unk8;
    double m_unk10;
    bool m_unk18;
};

struct ConsumerBinding {
    ConsumerBinding(const FrameBuffers& buffers = g_noFrameBuffers, int unk30 = 10,
                    const FrameSize& size = g_noFrameSize, int unk40 = 0, int unk44 = 0,
                    const PlaybackRange& range = PlaybackRange())
        : m_buffers(buffers), m_unk30(unk30), m_size(size), m_unk40(unk40), m_unk44(unk44), m_range(range)
    {
    }

    FrameBuffers m_buffers;
    int m_unk30;
    FrameSize m_size;
    int m_unk40;
    int m_unk44;
    PlaybackRange m_range;
};

struct ConsumerQuery {
    ConsumerQuery(int unk0 = 0, int unk4 = 0) : m_unk0(unk0), m_unk4(unk4) {}

    int m_unk0;
    int m_unk4;
};

enum ConsumerCommandType {
    ConsumerCommand_Bind,
    ConsumerCommand_Unbind,
    ConsumerCommand_Seek,
    ConsumerCommand_Query,
    ConsumerCommand_None
};

// A request from the game to the thread that decodes
struct ConsumerCommand {
    explicit ConsumerCommand(ConsumerCommandType type = ConsumerCommand_None) : m_type(type), m_seek(0) {}
    ConsumerCommand(ConsumerCommandType type, const FrameBuffers& buffers, int unk30, const FrameSize& size,
                    int unk40, int unk44, const PlaybackRange& range)
        : m_type(type), m_binding(buffers, unk30, size, unk40, unk44, range), m_seek(0)
    {
    }
    ConsumerCommand(ConsumerCommandType type, int seek) : m_type(type), m_seek(seek) {}
    ConsumerCommand(ConsumerCommandType type, int unk0, int unk4) : m_type(type), m_query(unk0, unk4), m_seek(0)
    {
    }

    ConsumerCommandType m_type;
    ConsumerBinding m_binding;
    ConsumerQuery m_query;
    int m_seek;
};

struct VideoFrame {
    FrameBuffers m_buffers;
    int m_unk30[4];
    double m_time;
    int m_unk48;
    int m_unk4C;
};

struct AudioFrame {
    double m_time;
    int m_unk8[4];
};

// The queues between the thread that decodes and the game, which shows the result
class ConsumerImpl {
public:
    ConsumerImpl();

    bool BindConsumer(const FrameBuffers& buffers, int unk30, const FrameSize& size, int unk40, int unk44,
                      const PlaybackRange& range);
    bool UnbindConsumer();
    bool Seek(int position);
    bool Query(int unk0, int unk4);

    void* SetUnk3978(void* value);
    void* GetUnk3978() const;

private:
    LLQueue<VideoFrame, 64> m_unk0;
    LLQueue<VideoFrame, 64> m_unk1458;
    LLQueue<AudioFrame, 64> m_unk28B0;
    LLQueue<AudioFrame, 64> m_unk2ED0;
    LLQueue<ConsumerCommand, 8> m_cmdQueue;
    void* m_unk3978;
};

}  // namespace videodecoder

#endif
