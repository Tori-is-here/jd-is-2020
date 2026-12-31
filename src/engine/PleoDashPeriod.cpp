#include "PleoDash.h"

#include "Archive.h"

#include <algorithm>
#include <functional>

namespace engine {

struct DeleteElement {
    void operator()(PleoDashAdaptationSet* x) const { delete x; }
};

static inline PleoDashAdaptationSet* CreateElement() { return new (Allocate(sizeof(PleoDashAdaptationSet), MemoryId_Video)) PleoDashAdaptationSet; }

PleoDashPeriod::PleoDashPeriod() : m_id(0), m_start(0.0f), m_duration(0.0f) {}

static void SerializeElement(Archive* archive, PleoDashAdaptationSet* x) { x->Serialize(*archive); }

PleoDashPeriod::~PleoDashPeriod()
{
    std::for_each(m_adaptationSets.begin(), m_adaptationSets.end(), DeleteElement());
    m_adaptationSets.clear();
}

void PleoDashPeriod::Serialize(Archive& archive)
{
    archive.SerializeBytes(m_id);
    archive.Serialize(reinterpret_cast<u32&>(m_start));
    archive.Serialize(reinterpret_cast<u32&>(m_duration));
    if (archive.IsReading())
    {
        u32 count = 0;
        archive.Serialize(count);
        m_adaptationSets.resize(static_cast<const u32&>(count));
        std::generate(m_adaptationSets.begin(), m_adaptationSets.end(), CreateElement);
    }
    else
    {
        u32 count = m_adaptationSets.size();
        archive.Serialize(count);
    }
    std::for_each(m_adaptationSets.begin(), m_adaptationSets.end(), std::bind1st(std::ptr_fun(SerializeElement), &archive));
}

float PleoDashPeriod::GetStart() { return m_start; }

unsigned int PleoDashPeriod::GetAdaptationSetCount() { return m_adaptationSets.size(); }

videodecoder::AdaptationSet* PleoDashPeriod::GetAdaptationSet(unsigned int index) { return m_adaptationSets[index]; }

}  // namespace engine
