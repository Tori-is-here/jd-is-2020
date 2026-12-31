#include "PleoDash.h"

#include "Archive.h"
#include "Engine.h"
#include "File.h"

namespace engine {

bbool SerializeVersion(Archive& archive, u32 version);

PleoDashMpd::PleoDashMpd(const Path& path) : m_isStatic(0), m_minBufferTime(0.0f), m_duration(0.0f), m_period(NULL)
{
    path.ToString(m_baseUrl);
}

PleoDashMpd::~PleoDashMpd() { delete m_period; }

const char* PleoDashMpd::GetBaseURL() { return m_baseUrl.CStr(); }

void PleoDashMpd::Serialize(Archive& archive)
{
    SerializeVersion(archive, 1);
    u8 isStatic = m_isStatic;
    archive.SerializeBytes(isStatic);
    m_isStatic = isStatic;
    archive.Serialize(reinterpret_cast<u32&>(m_minBufferTime));
    archive.Serialize(reinterpret_cast<u32&>(m_duration));
    if (archive.IsReading())
    {
        u32 hasPeriod = 0;
        archive.Serialize(hasPeriod);
        if (hasPeriod)
        {
            PleoDashPeriod* period = new (Allocate(sizeof(PleoDashPeriod), MemoryId_Video)) PleoDashPeriod;
            period->Serialize(archive);
            m_period = period;
        }
    }
    else
    {
        u32 hasPeriod = m_period != NULL;
        archive.Serialize(hasPeriod);
        if (m_period)
            m_period->Serialize(archive);
    }
}

bbool PleoDashMpd::Load(const Path& path, bbool exists)
{
    bbool result = 0;
    if (!exists && !GetFileServer()->Exists(path))
        return 0;
    BaseFile* file = GetFileServer()->Open(path, FileMode_Read);
    if (file)
    {
        u32 size = file->GetSize();
        if (size)
        {
            Archive archive(size, size, 1);
            file->Read(archive.GetData(), size);
            archive.StartReading();
            Serialize(archive);
            result = 1;
        }
        GetFileServer()->Close(file);
    }
    return result;
}

float PleoDashMpd::GetMinBufferTime() { return m_minBufferTime; }

float PleoDashMpd::GetDuration() { return m_duration; }

}  // namespace engine
