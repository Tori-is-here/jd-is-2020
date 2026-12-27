#include "InStream_MPD.h"
#include "Log.h"

#include <algorithm>
#include <string.h>

namespace videodecoder {

template <class C, class F>
void ForEach(C& container, F f)
{
    std::for_each(container.begin(), container.end(), f);
}




static void ConstructRepresentationRuntimeData(RepresentationRuntimeData& data, Representation* representation, InStream* stream)
{
    DECODER_ASSERT(stream != NULL, "InStream is expected to exist!");
    data.m_bandwidth = representation->GetBandwidth();
    data.m_initializationRange = representation->GetInitializationRange();
    data.m_indexRange = representation->GetIndexRange();
    data.m_stream = stream;
    data.m_id = representation->GetId();
}


static void DeleteRepresentationRuntimeData(RepresentationRuntimeData& data) {
    DECODER_ASSERT(data.m_stream != NULL, "InStream is expected to exist!");
    data.m_stream->Release();
    data.m_stream = NULL;
}



InStream_MPD::InStream_MPD(MPD* mpd, InStreamCreator* factory)
{
    DECODER_ASSERT(mpd != NULL, "MPD is expected to exist!");
    Init(mpd, factory);
}

InStream_MPD::~InStream_MPD()
{
    ForEach(m_representations, DeleteRepresentationRuntimeData);
    m_representations.clear();
}

void InStream_MPD::Release()
{
    Delete(this, __FILE__, __LINE__);
}

int InStream_MPD::Unk14()
{
    if (m_representations.empty())
        return 0;
    return m_representations[0].m_stream->Unk14();
}

unsigned long long InStream_MPD::Unk18()
{
    return 0;
}

const char* InStream_MPD::GetName()
{
    if (m_representations.empty())
        return 0;
    return m_representations[0].m_stream->GetName();
}

void InStream_MPD::Unk34()
{
    for (List::iterator i = m_representations.begin(), end = m_representations.end(); i != end; ++i)
        i->m_stream->Unk34();
}

bool InStream_MPD::Unk38()
{
    if (m_representations.empty())
        return true;
    return m_representations[0].m_stream->Unk38();
}

void InStream_MPD::GetError(DecoderError& error) const
{
    for (List::const_iterator i = m_representations.begin(), end = m_representations.end(); i != end; ++i)
    {
        i->m_stream->GetError(error);
        if (error.m_code != 0)
            break;
    }
}

// Opens a stream for each version of the video in WebM format
void InStream_MPD::Init(MPD* mpd, InStreamCreator* factory)
{
    Period* period = mpd->GetPeriod();
    if (period)
    {
        unsigned int sets = period->GetAdaptationSetCount();
        for (unsigned int i = 0; i < sets; ++i)
        {
            AdaptationSet* set = period->GetAdaptationSet(i);
            if (strcmp(set->GetMimeType(), "video/webm") == 0 && set->Unk2C())
            {
                unsigned int count = set->GetRepresentationCount();
                m_representations.reserve(count);
                for (unsigned int j = 0; j < count; ++j)
                {
                    Representation* representation = set->GetRepresentation(j);
                    InStream* stream = factory->CreateInStream(representation->GetBaseURL());
                    RepresentationRuntimeData data;
                    ConstructRepresentationRuntimeData(data, representation, stream);
                    List::iterator position =
                        std::lower_bound(m_representations.begin(), m_representations.end(), data);
                    m_representations.insert(position, data);
                }
            }
        }
    }
}

}  // namespace videodecoder
