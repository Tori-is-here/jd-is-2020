#ifndef ENGINE_MESH_3D_COMPONENT_H
#define ENGINE_MESH_3D_COMPONENT_H

#include "ActorComponent.h"
#include "Matrix44.h"

namespace engine {

// The nodes of a model
class Skeleton3D {
public:
    // -1 if there is none
    s32 FindNode(StringId name) const;
};

// Shows a model
class Mesh3DComponent : public ActorComponent {
public:
    static const u32 c_id = 0x1A7E999A;

    // Returns whether there is such a node
    bbool GetNodeMatrix(s32 node, Matrix44& result) const;
    const Skeleton3D* GetSkeleton() const { return m_skeleton; }

private:
    u8 m_unk10[0x3D8];
    Skeleton3D* m_skeleton;
};

}  // namespace engine

#endif  // ENGINE_MESH_3D_COMPONENT_H
