#include "InputActionMaps.h"
#include "Serializer.h"

namespace engine {

void InputActionMaps_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

// In the game the functions for the list of maps are inlined only this deep
#pragma inline_depth(6)
void InputActionMaps_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeVector(serializer, m_maps, flags);
    serializer.SerializeS32(NULL, m_unk30);
}

#pragma inline_depth(7)
InputActionMap::~InputActionMap()
{
    if (!m_inBlock)
    {
        for (Vector<InputAction*>::Iterator i = m_actions.begin(); i != m_actions.end(); ++i)
        {
            if (*i)
                delete *i;
        }
    }
    else
    {
        for (Vector<InputAction*>::Iterator i = m_actions.begin(); i != m_actions.end(); ++i)
        {
            if (*i)
                (*i)->DestroyInBlock();
        }
    }
    m_actions.clear();
}

void InputActionMaps_Template::SetInBlock()
{
    for (Vector<InputActionMap>::Iterator i = m_maps.begin(); i != m_maps.end(); ++i)
        (*i).SetInBlock();
}

InputActionMaps_Template::~InputActionMaps_Template() {}

}  // namespace engine
