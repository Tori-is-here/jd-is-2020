#ifndef ENGINE_MODEL_DATA_H
#define ENGINE_MODEL_DATA_H

#include "Aabb.h"
#include "Material.h"
#include "Matrix44.h"
#include "Mesh.h"
#include "StringId.h"
#include "Vector.h"

namespace engine {

class Archive;
class Path;
class Texture;

// The triangles of a 3D model. The names in this file are guesses
class ModelData {
public:
    // How much a bone moves a vertex
    struct Weight {
        f32 m_weight;
        u32 m_index;  // of the vertex or of the bone
    };

    // The numbers of what its corners use
    struct Triangle {
        u32 m_positions[3];
        u32 m_normals[3];
        u32 m_texturePositions[3];
        u32 m_vertices[3];
    };

    // Triangles with the same material
    struct Part {
        u32 m_materialIndex;
        Material m_material;
        Vector<Triangle> m_triangles;
    };

    struct Vertex {
        u32 m_position;
        u32 m_texturePosition;
    };

    struct Bone {
        StringId m_name;
        u32 m_node;  // of the skeleton
        Matrix44 m_matrix;
        Matrix44 m_inverse;
        Vector<Weight> m_weights;
        Vector<Weight> m_unk94;
        u32 m_unkA0;
    };

    // A position that is moved by a few bones
    struct BlendedPosition {
        u32 m_position;
        u32 m_count;
        Weight m_weights[4];
    };

    // A position that is moved by one bone
    struct RigidPosition {
        u32 m_position;
        u32 m_bone;
    };

    // The bones that move a position
    struct PositionWeights {
        u32 m_position;
        Vector<Weight> m_weights;
    };

    ModelData()
    {
        m_drawnPositions = NULL;
        m_isAnimated = 0;
        m_hasBounds = 0;
        m_unk84 = 0;
        m_nodeCount = 0;
    }

    bbool Load(const Path& path, bbool exists, bbool isNative);
    void Serialize(Archive& archive, bbool isNative);

    static void Clear(Mesh& mesh);
    void InitMesh(Mesh& mesh, bbool unk);
    // With where the nodes of the skeleton are
    void UpdateMesh(Mesh& mesh, f32 unk, const Vector<Matrix44>* matrices);
    void UpdateBounds();
    void GetBounds(Box& bounds, const Matrix44& transform) const;
    const Vec3& GetMin() const;
    const Vec3& GetMax() const;

    bbool HasBones() const { return m_bones.size() != 0; }
    void SetAnimated(bbool x) { m_isAnimated = x; }
    u32 GetMaterialIndex(u32 part) const { return m_parts[part].m_materialIndex; }

private:
    // Finds which bones move each position
    void InitWeights();
    void GetWeights(Vector<PositionWeights>& weights) const;
    void LimitWeights(Vector<PositionWeights>& weights) const;
    void NormalizeWeights(Vector<PositionWeights>& weights) const;
    void SetWeights(const Vector<PositionWeights>& weights);

    void CreateMesh(Mesh& mesh);
    void WriteIndices(Mesh& mesh);
    void WriteVertices(Mesh& mesh);
    void WriteBoneVertices(Mesh& mesh);
    void UpdateVertices(Mesh& mesh) const;
    void UpdatePositions(Mesh& mesh) const;
    void UpdateBonePositions(Mesh& mesh) const;

    Vector<Vec3> m_positions;
    Vector<Vec3> m_normals;
    Vector<Vec2> m_texturePositions;
    Vector<Part> m_parts;
    Vector<Vertex> m_vertices;
    Vector<Bone> m_bones;
    Vector<BlendedPosition> m_blendedPositions;
    Vector<RigidPosition> m_rigidPositions;
    Vector<u32> m_boneNodes;
    u32 m_nodeCount;
    Vector<Vec3> m_animatedPositions;
    const Vector<Vec3>* m_drawnPositions;  // one of the two
    bbool m_isAnimated;
    bbool m_unk84;
    bbool m_hasBounds;
    Vec3 m_min;
    Vec3 m_max;
};

// The materials of a component are used before those of its template
void LoadMeshMaterials(Texture* model, Mesh& mesh, const Vector<SerializedMaterial>& materials, const Vector<SerializedMaterial>& defaults);
void UnloadMeshMaterials(Texture* model, Mesh& mesh);

}  // namespace engine

#endif  // ENGINE_MODEL_DATA_H
