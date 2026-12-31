#include "Animation3D.h"

namespace engine {

void Animation3DList::Reserve(u32 count) { Vector<TextureReference>::Reserve(count); }

void Animation3DList::Add(const TextureReference& x) { push_back(x); }

bbool Animation3DList::Contains(const TextureReference& x) const
{
    for (u32 i = 0; i < size(); ++i)
    {
        if ((*this)[i].Get() == x.Get())
            return 1;
    }
    return 0;
}

}  // namespace engine
