#include "DecoderCommandExecutor.h"

#include <algorithm>

namespace videodecoder {

// The decoder thread may not ask for more than this
static unsigned int s_maxProcessor = 0x7;

// Starts the thread that runs the decoder
DecoderCommandExecutor::DecoderCommandExecutor(Decoder* decoder, unsigned int processor, int unk8, int priority)
    : m_decoder(decoder),
      m_clock(decoder->GetClock())
{
    // Set before the thread starts, because it reads them
    m_quit = false;
    m_thread = NULL;
    m_finished = false;

    ThreadParams params;
    params.m_name = "VPDecoderThread";
    params.m_processor = std::min(s_maxProcessor, processor);
    params.m_unk8 = unk8;
    params.m_priority = priority;
    params.m_stackSize = 0x20000;
    params.m_isDetached = false;
    m_thread = CreateThread(ThreadMain, this, params);
}

// Waits for the thread to end. A quit command has to be sent before this.
DecoderCommandExecutor::~DecoderCommandExecutor()
{
    if (m_thread) {
        JoinThread(m_thread);
        DestroyThread(m_thread);
        m_thread = NULL;
    }
}

// Called by the game's threads. Returns false if there are too many commands.
bool DecoderCommandExecutor::PushCommand(const DecoderCommand& command)
{
    if (!m_queue.IsFull()) {
        m_queue.push(command);
        return true;
    }
    return false;
}

// The decoder thread's loop: carry out the new commands, then decode as long
// as the decoder is playing and has room for another frame
void DecoderCommandExecutor::Run()
{
    while (!m_quit) {
        ProcessCommands();

        if (!m_quit) {
            m_decoder->Update();

            if (m_decoder->CanDecode() && m_decoder->GetState() == DecoderState_Playing) {
                m_decoder->Decode();
            } else {
                // Nothing to do yet
                SleepThread(2);
            }
        }
    }
}

// Carries out everything that was sent so far
void DecoderCommandExecutor::ProcessCommands()
{
    CollectCommands();
    ExecuteCommands();
}

// Takes the commands out of the queue, so that the game can send more
void DecoderCommandExecutor::CollectCommands()
{
    while (!m_queue.IsEmpty())
        m_commands.push_back(m_queue.pop());
}

// Carries out the collected commands in order
void DecoderCommandExecutor::ExecuteCommands()
{
    CommandList::iterator it = m_commands.begin();
    CommandList::iterator end = m_commands.end();

    for (; it != end; ++it) {
        const DecoderCommand& command = *it;

        switch (command.m_type) {
        case DecoderCommand_Open:
            m_decoder->Open();
            break;
        case DecoderCommand_Seek:
            m_decoder->Seek(command.m_arg.m_time);
            break;
        case DecoderCommand_Resume:
            m_decoder->Resume();
            break;
        case DecoderCommand_Pause:
            m_decoder->Pause();
            break;
        case DecoderCommand_Shutdown:
            m_decoder->Shutdown();
            break;
        case DecoderCommand_SetEndTime:
            m_decoder->SetEndTime(command.m_arg.m_time);
            break;
        case DecoderCommand_Quit:
            // Close the decoder and leave the loop
            m_decoder->Shutdown();
            m_quit = true;
            break;
        case DecoderCommand_SetConsumer:
            m_decoder->SetConsumer(command.m_arg.m_consumer);
            break;
        case DecoderCommand_RemoveConsumer:
            m_decoder->RemoveConsumer();
            break;
        case DecoderCommand_Query:
            m_decoder->Query(command.m_arg.m_query.m_what, command.m_arg.m_query.m_arg);
            break;
        default:
            // The two sides were built from different versions
            DECODER_LOG(LogLevel_Low, "Unknown decoder command received. Does the implementation need an update?");
            break;
        }
    }

    m_commands.clear();
}

int DecoderCommandExecutor::ThreadMain(void* arg)
{
    DecoderCommandExecutor* executor = static_cast<DecoderCommandExecutor*>(arg);
    executor->Run();
    executor->m_finished = true;
    return 0;
}

}  // namespace videodecoder
