#ifndef ENGINE_META_FRIEZE_H
#define ENGINE_META_FRIEZE_H

#include "Pickable.h"

namespace engine {

// Another kind of object of the scenes. The name is confirmed by the id
class MetaFrieze : public Pickable {
public:
    static const u32 c_id = 0xA2E15233;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Pickable::IsClassId(id);
    }

    static const char* GetTypeName();

    MetaFrieze();
    virtual ~MetaFrieze();

    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void LoadTemplate();

private:
    u8 m_unk[0xDC - sizeof(Pickable)];
};

}  // namespace engine

#endif  // ENGINE_META_FRIEZE_H
