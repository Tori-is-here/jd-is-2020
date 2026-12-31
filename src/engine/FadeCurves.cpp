#include "FadeCurves.h"

namespace engine {

static inline void DescribeValue(Serializer& serializer, u32 value)
{
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(value, NULL);
}

void FadeCurve_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void FadeCurve_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_type));
    DescribeValue(serializer, Type_Simple0);
    DescribeValue(serializer, Type_Simple1);
    DescribeValue(serializer, Type_Simple2);
    DescribeValue(serializer, Type_Simple3);
    DescribeValue(serializer, Type_Simple4);
    DescribeValue(serializer, Type_Simple5);
    DescribeValue(serializer, Type_Simple6);
    DescribeValue(serializer, Type_Split7);
    DescribeValue(serializer, Type_Split8);
    DescribeValue(serializer, Type_Split9);
    DescribeValue(serializer, Type_Split10);
    serializer.EndEnum();
    serializer.SerializeF32(NULL, m_start);
    serializer.SerializeF32(NULL, m_middle);
    serializer.SerializeF32(NULL, m_end);
}

FadeCurve_Template::FadeCurve_Template() : m_type(Type_Simple0), m_start(-15.0f), m_middle(-15.0f), m_end(-15.0f) {}

// The game never calls this. What it did is a guess that puts the functions of
// the map in the right order
void FadeCurves::Clear()
{
    {
        Map<FadeCurveId, FadeCurve*> empty;
    }
    clear();
}

FadeCurves::~FadeCurves()
{
    for (Iterator i = GetBegin(); i != GetEnd(); ++i)
        delete (*i).m_second;
    clear();
}

void FadeCurves::Init(const Vector<FadeCurve_Template>& templates)
{
    for (const FadeCurve_Template* i = templates.begin(); i != templates.end(); ++i)
    {
        switch (i->m_type.GetValue())
        {
        case FadeCurve_Template::Type_Simple0:
        case FadeCurve_Template::Type_Simple1:
        case FadeCurve_Template::Type_Simple2:
        case FadeCurve_Template::Type_Simple3:
        case FadeCurve_Template::Type_Simple4:
        case FadeCurve_Template::Type_Simple5:
        case FadeCurve_Template::Type_Simple6:
        {
            FadeCurve* curve = new (MemoryId_Sound) SimpleFadeCurve(i->m_middle);
            (*this)[i->m_type] = curve;
            break;
        }
        case FadeCurve_Template::Type_Split7:
        case FadeCurve_Template::Type_Split8:
        case FadeCurve_Template::Type_Split9:
        case FadeCurve_Template::Type_Split10:
        {
            FadeCurve* curve = new (MemoryId_Sound) SplitFadeCurve(i->m_start, i->m_middle, i->m_end);
            (*this)[i->m_type] = curve;
            break;
        }
        }
    }
}

}  // namespace engine
