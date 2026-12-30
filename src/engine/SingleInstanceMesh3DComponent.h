#ifndef ENGINE_SINGLE_INSTANCE_MESH3_D_COMPONENT_H
#define ENGINE_SINGLE_INSTANCE_MESH3_D_COMPONENT_H

#include "GraphicComponent.h"
#include "Mesh3DComponent.h"

namespace engine {

// Shows a 3D model that all of its users share. The name of the class is known
class SingleInstanceMesh3DComponent : public GraphicComponent {
public:
    static const u32 c_id = 0x53E32AF7;

    void SetRotation(f32 x, f32 y);

    SkinnedMesh& GetFirstMesh() { return m_meshes.size() ? m_meshes[0] : m_mesh; }

private:
    u8 m_unk[0x234 - sizeof(GraphicComponent)];
    SkinnedMesh m_mesh;
    Vector<SkinnedMesh> m_meshes;
};

}  // namespace engine

#endif  // ENGINE_SINGLE_INSTANCE_MESH3_D_COMPONENT_H
