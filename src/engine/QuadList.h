#ifndef ENGINE_QUAD_LIST_H
#define ENGINE_QUAD_LIST_H

#include "Mesh.h"
#include "ObjectReference.h"
#include "SmallVector.h"

namespace engine {

class RenderWorld;
class Texture;

// Rectangles that are drawn with parts of one texture. The texture's file can
// divide it into frames
class QuadList {
public:
    QuadList();
    ~QuadList();

    void Init(const Material& material, u32 capacity);
    // The corners are the ones at the top left, bottom left, bottom right and
    // top right
    void Add(u32 frame, const Vec2& topLeft, const Vec2& bottomLeft, const Vec2& bottomRight, const Vec2& topRight, u32 color, f32 depth);
    void Draw(void* view, f32 depth, const ObjectReference& owner, RenderWorld* world);

    // -1 if the texture isn't loaded
    u32 GetFrameCount();
    void SetParameters(const PrimitiveParameters& x) { m_parameters = x; }

private:
    void CreateBuffers();
    // 0 if the texture isn't loaded
    bbool GetTextureCorners(u32 frame, Vec2* corners);
    bbool IsReady();
    Texture* GetTexture() { return m_mesh.GetMaterial(m_mesh.GetPart(0).m_unk0).GetTexture(0).Get(); }

    u32 m_capacity;
    Material m_material;
    Mesh m_mesh;
    SmallVector<MeshVertex, 1, 5> m_vertices;
    PrimitiveParameters m_parameters;
};

}  // namespace engine

#endif  // ENGINE_QUAD_LIST_H
