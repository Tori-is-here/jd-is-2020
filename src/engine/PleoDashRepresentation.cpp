#include "PleoDash.h"

#include "Archive.h"

namespace engine {

PleoDashRepresentation::PleoDashRepresentation() : m_id(0), m_bandwidth(0)
{
    m_initializationRange.m_first = 0;
    m_initializationRange.m_last = 0;
    m_indexRange.m_first = 0;
    m_indexRange.m_last = 0;
}

void PleoDashRepresentation::Serialize(Archive& archive)
{
    archive.SerializeBytes(m_id);
    archive.SerializeBytes(m_bandwidth);
    m_baseUrl.Serialize(archive);
    archive.SerializeBytes(m_initializationRange.m_first);
    archive.SerializeBytes(m_initializationRange.m_last);
    archive.SerializeBytes(m_indexRange.m_first);
    archive.SerializeBytes(m_indexRange.m_last);
}

PleoDashRepresentation::~PleoDashRepresentation() {}

const char* PleoDashRepresentation::GetBaseURL() { return m_baseUrl.CStr(); }

const videodecoder::ByteRange& PleoDashRepresentation::GetInitializationRange() { return m_initializationRange; }

const videodecoder::ByteRange& PleoDashRepresentation::GetIndexRange() { return m_indexRange; }

}  // namespace engine
