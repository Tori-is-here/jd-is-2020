#include "FacadeImpl.h"
#include "DecoderManager.h"
#include "Factory.h"
#include "VideoClipDirector.h"

namespace videodecoder {

FacadeImpl::FacadeImpl() : m_factory(NULL), m_manager(NULL), m_director(NULL)
{
    m_params.SetDefaults();
}







bool FacadeImpl::Init(const FacadeParams& params)
{
    m_params = params;
    m_factory = new (Alloc(sizeof(Factory), GetDefaultAlignment(), __FILE__, __LINE__, MemoryTag_Facade)) Factory(m_params.m_codec);
    m_manager = new (Alloc(sizeof(DecoderManager), GetDefaultAlignment(), __FILE__, __LINE__, MemoryTag_Facade)) DecoderManager;
    m_director = new (Alloc(sizeof(VideoClipDirector), GetDefaultAlignment(), __FILE__, __LINE__, MemoryTag_Facade)) VideoClipDirector(m_manager);
    return true;
}


void FacadeImpl::Shutdown()
{
    Delete(m_director, __FILE__, __LINE__);
    m_director = NULL;

    Delete(m_manager, __FILE__, __LINE__);
    m_manager = NULL;

    Delete(m_factory, __FILE__, __LINE__);
    m_factory = NULL;
}

bool FacadeImpl::IsInitialized()
{
    return m_factory && m_manager && m_director;
}

void FacadeImpl::Update()
{
    m_director->Update();
    m_manager->Update();
}

void FacadeImpl::WaitForRemovedClips()
{
    m_director->WaitForRemovedClips();
}

DecoderHandle FacadeImpl::AddVideoClip(const VideoClipParams& params, const DecoderConfig* config)
{
    return m_director->AddVideoClip(params, config ? *config : m_params.m_decoder, m_factory);
}

void FacadeImpl::RemoveVideoClip(DecoderHandle handle)
{
    m_director->RemoveVideoClip(handle);
}

bool FacadeImpl::IsVideoClipRemoved(DecoderHandle handle) const
{
    return m_director->IsVideoClipRemoved(handle);
}

bool FacadeImpl::IsVideoClipOpen(DecoderHandle handle) const
{
    return m_director->IsVideoClipOpen(handle);
}

bool FacadeImpl::IsVideoClipStarving(DecoderHandle handle) const
{
    return m_director->IsVideoClipStarving(handle);
}

void FacadeImpl::GetError(DecoderHandle handle, DecoderError& error) const
{
    m_director->GetError(handle, error);
}

void FacadeImpl::SeekVideoClip(DecoderHandle handle, double time)
{
    m_director->SeekVideoClip(handle, time);
}

void FacadeImpl::Query(DecoderHandle handle, int what, const void* arg)
{
    m_director->Query(handle, what, arg);
}

void FacadeImpl::BindConsumer(DecoderHandle handle, Consumer* consumer)
{
    m_director->BindConsumer(handle, consumer);
}

void FacadeImpl::UnbindConsumer(DecoderHandle handle)
{
    m_director->UnbindConsumer(handle);
}

void FacadeImpl::PauseAll()
{
    m_director->PauseAll();
}

void FacadeImpl::ResumeAll()
{
    m_director->ResumeAll();
}

}  // namespace videodecoder
