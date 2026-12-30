#include "DecoderManager.h"
#include "VideoClip.h"

#include <algorithm>

namespace videodecoder {








DecoderManager::DecoderManager() {}

DecoderManager::~DecoderManager()
{
    DECODER_ASSERT(m_lists.m_active.empty(), "There are still running decoders in the list!");
    DECODER_ASSERT(m_lists.m_removed.empty(), "There are still decoders in the 'to remove' list!");
}

struct HasHandle {
    HasHandle(const DecoderHandle handle) : m_handle(handle) {}
    bool operator()(const DecoderListEntry& entry) const { return m_handle == entry.m_handle; }
    DecoderHandle m_handle;
};

static bool IsMissing(const DecoderList& list, DecoderHandle handle)
{
    return std::find_if(list.begin(), list.end(), HasHandle(handle)) == list.end();
}

void DecoderManager::AddDecoder(DecoderHandle handle, Decoder* decoder) {
    DECODER_ASSERT(IsMissing(m_lists.m_active, handle), "Decoder already in the active list!");
    DECODER_ASSERT(IsMissing(m_lists.m_removed, handle), "Decoder already in the remove list!");

    const VideoClip* clip = GetVideoClip(handle);
    DecoderListEntry entry;
    entry.Create(handle, decoder, clip->GetConfig().m_threading.m_processor, clip->GetConfig().m_threading.m_unk8, clip->GetConfig().m_threading.m_priority);
    m_lists.m_active.push_back(entry);
}
















void DecoderManager::RemoveDecoderAsync(DecoderHandle handle)
{
    DecoderList::iterator i = std::find_if(m_lists.m_active.begin(), m_lists.m_active.end(), HasHandle(handle));
    if (i != m_lists.m_active.end())
    {
        DecoderCommand command(DecoderCommand_Quit, handle);
        PushCommand(command);
        m_lists.m_removed.emplace_back(*i);
        m_lists.m_active.erase(i);
    }
    else
        DECODER_WARN(LogLevel_Low, "videoClip not in the active list!");
}



bool DecoderManager::IsDecoderRemoved(DecoderHandle handle) {
    DECODER_ASSERT(IsMissing(m_lists.m_active, handle), "Decoder still in the active list! Function result is undefined!");
    return IsMissing(m_lists.m_removed, handle);
}








bool DecoderManager::PushCommand(const DecoderCommand& command)
{
    bool pushed = false;
    DecoderList& list = m_lists.m_active;
    DecoderList::iterator i = std::find_if(list.begin(), list.end(), HasHandle(command.m_decoder));
    if (i != list.end())
        pushed = i->m_executor->PushCommand(command);
    else
        DECODER_WARN(LogLevel_Low, "Discarding a command in a command queue because video clip is not found.");
    return pushed;
}

void DecoderManager::Update()
{
    DestroyRemovedDecoders();
}

void DecoderManager::DestroyRemovedDecoders()
{
    DecoderList& list = m_lists.m_removed;
    DecoderList::iterator i = list.begin();
    DecoderList::iterator end = list.end();
    DecoderList::iterator out = i;
    for (; i != end; ++i)
    {
        if (i->m_executor->IsFinished())
            i->Destroy();
        else
            *out++ = *i;
    }
    list.erase(out, list.end());
}

}  // namespace videodecoder
