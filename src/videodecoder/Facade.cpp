#include "Facade.h"
#include "FacadeImpl.h"
#include "Log.h"
#include "Memory.h"
#include "Thread.h"

namespace videodecoder {

Facade* Facade::s_instance;




void Facade::Create(MemoryManager* memoryManager, ThreadManager* threadManager, Logger* logger)
{
    if (s_instance)
        DECODER_WARN(LogLevel_Low, "Calling Facade::Create() on already created facade. Ignoring the call.");
    if (!s_instance)
    {
        g_memoryManager = memoryManager;
        g_threadManager = threadManager;
        g_logger = logger;

        s_instance = new (Alloc(sizeof(Facade), GetDefaultAlignment(), __FILE__, __LINE__, MemoryTag_Facade)) Facade;
    }
}

void Facade::Destroy()
{
    Delete(s_instance, __FILE__, __LINE__);
    s_instance = NULL;
    g_memoryManager = NULL;
    g_threadManager = NULL;
    g_logger = NULL;
}

Facade::Facade()
{
    m_impl = new (Alloc(sizeof(FacadeImpl), GetDefaultAlignment(), __FILE__, __LINE__, MemoryTag_Facade)) FacadeImpl;
}


Facade::~Facade()
{
    Delete(m_impl, __FILE__, __LINE__);
}

bool Facade::Init(const FacadeParams& params)
{
    return m_impl->Init(params);
}

void Facade::Shutdown()
{
    m_impl->Shutdown();
}

bool Facade::IsInitialized()
{
    return m_impl->IsInitialized();
}

void Facade::Update()
{
    m_impl->Update();
}

void Facade::WaitForRemovedClips()
{
    m_impl->WaitForRemovedClips();
}

DecoderHandle Facade::AddVideoClip(const VideoClipParams& params, const DecoderConfig* config)
{
    return m_impl->AddVideoClip(params, config);
}

void Facade::RemoveVideoClip(DecoderHandle handle)
{
    m_impl->RemoveVideoClip(handle);
}

bool Facade::IsVideoClipRemoved(DecoderHandle handle) const
{
    return m_impl->IsVideoClipRemoved(handle);
}

bool Facade::IsVideoClipOpen(DecoderHandle handle) const
{
    return m_impl->IsVideoClipOpen(handle);
}

bool Facade::IsVideoClipStarving(DecoderHandle handle) const
{
    return m_impl->IsVideoClipStarving(handle);
}

DecoderError Facade::GetError(DecoderHandle handle) const
{
    DecoderError error;
    m_impl->GetError(handle, error);
    return error;
}

void Facade::SeekVideoClip(DecoderHandle handle, double time)
{
    m_impl->SeekVideoClip(handle, time);
}

void Facade::Query(DecoderHandle handle, int what, const void* arg)
{
    m_impl->Query(handle, what, arg);
}

void Facade::BindConsumer(DecoderHandle handle, Consumer* consumer)
{
    m_impl->BindConsumer(handle, consumer);
}

void Facade::UnbindConsumer(DecoderHandle handle)
{
    m_impl->UnbindConsumer(handle);
}

void Facade::PauseAll()
{
    m_impl->PauseAll();
}

void Facade::ResumeAll()
{
    m_impl->ResumeAll();
}

}  // namespace videodecoder
