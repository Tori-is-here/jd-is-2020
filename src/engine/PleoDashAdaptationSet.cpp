#include "PleoDash.h"

#include "Archive.h"

#include <algorithm>
#include <functional>

namespace engine {

struct DeleteElement {
    void operator()(PleoDashRepresentation* x) const { delete x; }
};

static inline PleoDashRepresentation* CreateElement() { return new (Allocate(sizeof(PleoDashRepresentation), MemoryId_Video)) PleoDashRepresentation; }

PleoDashAdaptationSet::PleoDashAdaptationSet()
    : m_id(0), m_width(0), m_height(0), m_frameRate(0), m_subsegmentStartsWithSap(0), m_subsegmentAlignment(false),
      m_bitstreamSwitching(false)
{
}

static void SerializeElement(Archive* archive, PleoDashRepresentation* x) { x->Serialize(*archive); }

PleoDashAdaptationSet::~PleoDashAdaptationSet()
{
    std::for_each(m_representations.begin(), m_representations.end(), DeleteElement());
    m_representations.clear();
}

void PleoDashAdaptationSet::Serialize(Archive& archive)
{
    archive.SerializeBytes(m_id);
    m_mimeType.Serialize(archive);
    m_codecs.Serialize(archive);
    archive.SerializeBytes(m_width);
    archive.SerializeBytes(m_height);
    archive.SerializeBytes(m_frameRate);
    archive.SerializeBytes(m_subsegmentStartsWithSap);
    archive.SerializeBytes(m_subsegmentAlignment);
    archive.SerializeBytes(m_bitstreamSwitching);
    if (archive.IsReading())
    {
        u32 count = 0;
        archive.Serialize(count);
        m_representations.resize(static_cast<const u32&>(count));
        std::generate(m_representations.begin(), m_representations.end(), CreateElement);
    }
    else
    {
        u32 count = m_representations.size();
        archive.Serialize(count);
    }
    std::for_each(m_representations.begin(), m_representations.end(), std::bind1st(std::ptr_fun(SerializeElement), &archive));
}

const char* PleoDashAdaptationSet::GetMimeType() { return m_mimeType.CStr(); }

const char* PleoDashAdaptationSet::GetCodecs() { return m_codecs.CStr(); }

bool PleoDashAdaptationSet::HasSubsegmentAlignment() { return m_subsegmentAlignment; }

bool PleoDashAdaptationSet::HasBitstreamSwitching() { return m_bitstreamSwitching; }

unsigned int PleoDashAdaptationSet::GetRepresentationCount() { return m_representations.size(); }

videodecoder::Representation* PleoDashAdaptationSet::GetRepresentation(unsigned int index) { return m_representations[index]; }

}  // namespace engine
