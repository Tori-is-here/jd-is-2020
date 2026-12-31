#include "Engine.h"

#include "FloatMath.h"
#include "Random.h"
#include "SoundCategories.h"
#include "SoundConfig.h"
#include "SoundInstance.h"

#include <algorithm>

namespace engine {

BaseSoundInstance::BaseSoundInstance() : m_handle(SoundHandle::c_none), m_category(NULL), m_actorCategory(NULL) { Reset(0); }

void BaseSoundInstance::Reset(bbool keepsHandle)
{
    if (!keepsHandle)
    {
        m_handle.Clear();
        m_state = State_None;
    }
    m_fadeTime = 0.0f;
    m_fadeInTime = 0.0f;
    m_fadeOutTime = 0.0f;
    m_unk34 = 0.0f;
    m_isPaused = 0;
    m_pauses = 0;
    m_pauseTime = 0.0f;
    m_pauseMask = u32(-1);
    m_volume = 0.0f;
    m_unk8 = 0.0f;
    m_playedVolume = -100.0f;
    m_delay = 0.0f;
    m_isStarting = 0;
}

void BaseSoundInstance::FadeOut(f32 time)
{
    if (IsPlaying())
    {
        m_state = State_Stopping;
        if (time >= 0.0f)
            SetFadeOut(time);
        else if (m_fadeOutTime >= 0.0f)
            SetFadeOut(m_fadeOutTime);
        if (m_fadeOutTime <= 0.0f)
            StopNow();
    }
}

void BaseSoundInstance::Clear()
{
    RemoveFromCategories();
    Reset(0);
}

void BaseSoundInstance::UpdateFades(f32 seconds)
{
    if (m_isStarting)
    {
        SetPlaying();
        m_isStarting = 0;
    }
    if (m_pauses)
    {
        if (m_pauseTime <= 0.0f && !m_isPaused && GetVoice())
        {
            PauseVoice();
            OnPaused();
            m_isPaused = 1;
        }
    }
    else if (m_isPaused && GetVoice())
    {
        ResumeVoice();
        OnResumed();
        m_isPaused = 0;
    }
    if (m_pauseTime > 0.0f)
        m_pauseTime -= seconds;
    bbool isSynchronized = GetVoice() ? GetVoice()->IsSynchronized() : 0;
    if (m_fadeTime > 0.0f && m_state != State_Waiting && !m_pauses && !isSynchronized)
    {
        m_fadeTime -= seconds;
        if (m_fadeTime <= 0.0f)
        {
            m_fadeInTime = 0.0f;
            m_fadeTime = 0.0f;
        }
    }
    if (m_delay > 0.0f)
        m_delay = std::max<f32>(0.0f, m_delay - seconds);
}

void BaseSoundInstance::Pause(f32 time, u32 mask)
{
    if (GetVoice())
    {
        Voice::StartMode mode = Voice::StartMode(GetVoice()->IsSynchronized());
        if (mode != Voice::StartMode_Free)
            return;
    }
    mask &= m_pauseMask;
    if (!m_pauses && mask)
    {
        if (m_pauseTime > 0.0f)
        {
            f32 pauseTime = GetSound()->GetPauseTime();
            f32 left = 1.0f - m_pauseTime / GetSound()->GetResumeTime();
            m_pauseTime = left * pauseTime;
        }
        else
            m_pauseTime = time;
    }
    m_pauses |= mask;
}

void BaseSoundInstance::Resume(f32 time, u32 mask)
{
    mask &= m_pauseMask;
    m_pauses &= ~mask;
    if (!m_pauses && mask)
    {
        if (m_pauseTime > 0.0f)
        {
            f32 resumeTime = GetSound()->GetResumeTime();
            f32 left = 1.0f - m_pauseTime / GetSound()->GetPauseTime();
            m_pauseTime = left * resumeTime;
        }
        else
            m_pauseTime = time;
    }
}

inline f32 BaseSoundInstance::GetPauseFade()
{
    f32 fade;
    if (m_pauseTime > 0.0f)
    {
        fade = 1.0f;
        if (m_pauses)
        {
            if (GetSound()->GetPauseTime())
                fade = Clamp(m_pauseTime / GetSound()->GetPauseTime(), 0.0f, 1.0f);
        }
        else
        {
            if (GetSound()->GetResumeTime())
                fade = Clamp(1.0f - m_pauseTime / GetSound()->GetResumeTime(), 0.0f, 1.0f);
        }
    }
    else if (m_pauses)
        fade = 0.0f;
    else
        fade = 1.0f;
    return fade;
}

inline f32 BaseSoundInstance::GetFade()
{
    if (m_fadeTime > 0.0f)
    {
        bbool isSynchronized = GetFirstVoice() ? GetFirstVoice()->IsSynchronized() : 0;
        if (m_state == State_Stopping)
            return Clamp(m_fadeTime / m_fadeOutTime, 0.0f, 1.0f);
        if (m_state == State_Playing || isSynchronized)
            return Clamp(1.0f - m_fadeTime / m_fadeInTime, 0.0f, 1.0f);
        return 1.0f;
    }
    if (m_state == State_Stopping && m_fadeOutTime > 0.0f)
        return 0.0f;
    return 1.0f;
}

f32 BaseSoundInstance::GetFadeVolume()
{
    f32 fade = GetFade();
    f32 pauseFade = GetPauseFade();
    return SoundDecibels::Get()->GetDecibels(fade * pauseFade);
}

void BaseSoundInstance::FadeIn() { m_fadeTime = m_fadeInTime; }

void BaseSoundInstance::SetFadeOut(f32 time)
{
    if (m_fadeTime <= 0.0f || time <= 0.0f)
        m_fadeTime = time;
    else
    {
        f32 done = 0.0f;
        if (m_fadeInTime > 0.0f)
            done = 1.0f - m_fadeTime / m_fadeInTime;
        else if (m_fadeOutTime > 0.0f)
            done = m_fadeTime / m_fadeOutTime;
        m_fadeTime = done * time;
    }
    m_fadeOutTime = time;
}

void BaseSoundInstance::RemoveFromCategories()
{
    if (m_actorCategory)
        m_actorCategory->Remove(static_cast<SoundInstance*>(this));
    m_actorCategory = NULL;
    if (m_category)
        m_category->Remove(static_cast<SoundInstance*>(this));
    m_category = NULL;
}

f32 BaseSoundInstance::GetLoudness()
{
    f32 loudness = m_volume + m_unk8;
    if (m_state == State_Playing)
        loudness += SoundDecibels::Get()->GetDecibels(GetFade());
    return loudness;
}

void BaseSoundInstance::SetDelay(f32 delay, f32 random)
{
    m_delay = std::max<f32>(0.0f, delay + RandomGenerator::Get().GetFloat(-random, random));
    if (m_delay)
        m_state = State_Waiting;
}

void BaseSoundInstance::Unk34B358()
{
    if (GetVoice())
        GetVoice()->Unk3C();
}

void BaseSoundInstance::Unk34B3BC()
{
    if (GetVoice())
        GetVoice()->Unk40();
}

void BaseSoundInstance::StartVoice()
{
    if (GetVoice())
    {
        GetVoice()->Start();
        m_isStarting = 1;
    }
}

void BaseSoundInstance::Start()
{
    FadeIn();
    Unk5C();
    Update(0.0f);
}

void BaseSoundInstance::SetPlaying() { m_state = State_Playing; }

}  // namespace engine
