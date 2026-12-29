#include "Serializer.h"
#include "String8.h"

namespace engine {

// Its characters are in the memory
void ObjectMemory::SetText(String8& text, u32 length)
{
    if (m_data)
    {
        if (length)
        {
            Align(1);
            text.SetStatic(reinterpret_cast<char*>(m_data + m_position), length);
            m_position += length + 1;
        }
        else
            text.SetStatic(NULL, 0);
    }
}

}  // namespace engine
