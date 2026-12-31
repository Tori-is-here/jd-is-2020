#include "SoundBus.h"
#include "SoundFilter.h"
#include "SoundSettings.h"

namespace engine {

NamedSoundBus::NamedSoundBus(const SoundBus_Template* x) : m_template(x), m_outputs(0)
{
    SetVolume(x->m_volume.m_decibels, 0.0f);
    switch (x->m_filterType)
    {
    case SoundBus_Template::FilterType_LowPass:
        AddFilter(SoundFilter(SoundFilter::Type_LowPass, x->GetFrequency(), x->GetQuality()), 0.0f);
        break;
    case SoundBus_Template::FilterType_BandPass:
        AddFilter(SoundFilter(SoundFilter::Type_BandPass, x->GetFrequency(), x->GetQuality()), 0.0f);
        break;
    case SoundBus_Template::FilterType_HighPass:
        AddFilter(SoundFilter(SoundFilter::Type_HighPass, x->GetFrequency(), x->GetQuality()), 0.0f);
        break;
    }
}

NamedSoundBus::~NamedSoundBus() {}

}  // namespace engine
