#include "Engine.h"
#include "MusicTrackStarts.h"
#include "SoundReadThread.h"

namespace engine {

MusicTrackStarts::MusicTrackStarts() : m_thread(NULL), m_reading(NULL), m_closing(NULL), m_loading(NULL) {}

MusicTrackStarts::~MusicTrackStarts() { m_reader.Close(); }

void MusicTrackStarts::Init()
{
    if (GetSoundAdapter())
        m_thread = GetSoundAdapter()->GetReadThread();
}

void MusicTrackStarts::Update()
{
    if (m_closing && m_closing->IsDone())
    {
        m_thread->Free(m_closing);
        m_closing = NULL;
    }
    if (m_reading && m_reading->IsDone())
    {
        s64 size = m_loading->GetMemory()->GetSize();
        s64 readSize = m_reading->GetReadSize();
        size = u64(size) < readSize ? size : readSize;
        m_thread->Free(m_reading);
        m_reading = NULL;
        m_loading->SetLoaded(1);
        m_loading->SetSize(size);
        Remove(m_loading);
        m_loading = NULL;
        m_closing = m_thread->Close(&m_reader);
    }
    if (m_reading || m_closing)
        return;
    if (m_loading)
    {
        if (m_loading->IsFileLoaded())
        {
            Path path = GetFiles()->Resolve(m_loading->GetTrackData()->GetPath(), 1);
            m_reader.SetPath(path);
            SoundMemory* memory = m_loading->GetMemory();
            m_reading = m_thread->Read(&m_reader, m_loading->GetPosition(), memory->GetSize(), memory->GetData(), 0);
        }
    }
    else if (!m_reading && !m_loading)
    {
        for (Vector<MusicTrackStart*>::Iterator i = m_starts.begin(); i != m_starts.end(); ++i)
        {
            if (!(*i)->IsLoaded())
            {
                m_loading = *i;
                m_loading->AddUser();
                if (m_loading->IsFileLoaded())
                    Update();
                break;
            }
        }
    }
}

MusicTrackStart* MusicTrackStarts::Add(const MusicTrackData* data, TapeBeat start)
{
    for (Vector<MusicTrackStart*>::Iterator i = m_starts.begin(); i != m_starts.end(); ++i)
    {
        MusicTrackStart* x = *i;
        if (x->GetTrackData() == data && x->GetStart().GetValue() == start.GetValue())
        {
            x->AddUser();
            return x;
        }
    }
    MusicTrackStart* x = new (MemoryId_Sound) MusicTrackStart(data, start);
    m_starts.push_back(x);
    x->AddUser();
    return x;
}

void MusicTrackStarts::Remove(MusicTrackStart* x)
{
    x->RemoveUser();
    if (x->GetUserCount() == 0)
    {
        for (u32 i = 0; i < m_starts.size(); ++i)
        {
            if (m_starts[i] == x)
            {
                m_starts.RemoveIndex(i);
                delete x;
                return;
            }
        }
    }
}

MusicTrackStart* MusicTrackStarts::Find(const MusicTrackData* data, u32 position)
{
    for (Vector<MusicTrackStart*>::Iterator i = m_starts.begin(); i != m_starts.end(); ++i)
    {
        MusicTrackStart* x = *i;
        if (x->GetTrackData() == data && x->GetPosition() == position)
        {
            x->AddUser();
            return x;
        }
        // The result isn't used
        if (x->GetTrackData() == data)
            x->GetPosition();
    }
    return NULL;
}

}  // namespace engine
