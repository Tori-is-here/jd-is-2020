#ifndef ENGINE_GFX_ADAPTER_H
#define ENGINE_GFX_ADAPTER_H

#include "Engine.h"
#include "FogBox.h"
#include "LightList.h"
#include "Matrix44.h"
#include "Mesh.h"
#include "RenderTarget.h"
#include "ShaderManager.h"
#include "SmallVector.h"
#include "TextureReference.h"
#include "Vector.h"
#include "VertexBuffer.h"

namespace engine {

struct FluidPatch;
class GfxAdapter;
class MaskResolver;
class PostProcessParameters;
class RenderWorld;

// A picture that is drawn to another one. The names are guesses
struct PixelTarget {
    void UpdatePixelSize()
    {
        f32 width = m_width, targetWidth = m_targetWidth;
        m_pixelWidth = 1.0f / (width == targetWidth ? width : targetWidth);
        f32 height = m_height, targetHeight = m_targetHeight;
        m_pixelHeight = 1.0f / (height == targetHeight ? height : targetHeight);
    }

    u8 m_unk0[0x9C];
    u32 m_width;
    u32 m_height;
    f32 m_pixelWidth;
    f32 m_pixelHeight;
    u8 m_unkAC[0x24];
    u32 m_targetWidth;
    u32 m_targetHeight;
};

struct RenderItem {
    Primitive* m_primitive;
    f32 m_depth;
    s32 m_order;
};

struct Unk1ACResult {
    Unk1ACResult() : m_unk0(0), m_unk4(0), m_unk6(0), m_unk8(0x7F), m_unk9(0), m_unkA(0), m_unkC(0), m_unk14(0) {}

    u32 m_unk0;
    u16 m_unk4;
    u16 m_unk6;
    u16 m_unk8 : 7;
    u16 m_unk9 : 8;
    u16 m_unkA : 1;
    u32 m_unkC;
    StringId m_unk10;
    u32 m_unk14;
};

// Something to draw for each depth
class RenderList {
public:
    RenderList();

    void Sort();
    void Clear();
    void Add(Primitive* primitive, f32 depth, u32 order)
    {
        RenderItem& item = m_items.push_back();
        item.m_depth = depth;
        item.m_order = order;
        item.m_primitive = primitive;
    }
    void AddFlags(u32 flags) { m_flags |= flags; }

    u32 GetSize() const { return m_items.size(); }
    bbool IsEmpty() const { return !m_items.size(); }
    // Those of all primitives in it
    u32 GetFlags() const { return m_flags; }
    RenderItem& operator[](u32 i) { return m_items[i]; }

private:
    Vector<RenderItem> m_items;
    u32 m_flags;
};

// Everything that is drawn in a view
class RenderWorld {
public:
    static const s32 c_layerCount = 32;

    RenderList& GetTransparent() { return m_transparent; }
    RenderList& GetOpaque() { return m_opaque; }
    RenderList& GetPostProcesses() { return m_postProcesses; }
    RenderList& GetLayer(u32 i) { return m_layers[i]; }
    bbool IsEmpty() const;
    void Clear()
    {
        m_transparent.Clear();
        m_opaque.Clear();
        m_unk20.Clear();
        m_postProcesses.Clear();
        for (u32 i = 0; i < c_layerCount; ++i)
            m_layers[i].Clear();
    }

    RenderList m_transparent;
    RenderList m_opaque;
    RenderList m_unk20;
    RenderList m_postProcesses;
    RenderList m_layers[c_layerCount];  // 2D
};

class WorldList {
public:
    static const u32 c_noWorld = -1;

    WorldList() {}

    u32 GetActive();
    void Clear(u32 i);
    // Changes the picture in the views after what is at the depth
    void AddPostProcess(void* views, PostProcessParameters* parameters, f32 depth, const ObjectReference& object, RenderWorld* world);
    void AddMesh(void* views, Primitive* primitive, f32 depth, const ObjectReference& object, RenderWorld* world);
    void Unk2AFC4C(void* views, Primitive* primitive, f32 depth, const ObjectReference& object, RenderWorld* world);
    void Shutdown();
    // The same for one view
    void AddToLayer(View* view, Primitive* primitive, f32 depth, const ObjectReference& object, u32 order);
    void AddMesh(View* view, Primitive* primitive, f32 depth, const ObjectReference& object, RenderWorld* world);
    void Unk2AFC4C(View* view, Primitive* primitive, f32 depth, const ObjectReference& object, RenderWorld* world);
    void AddPostProcess(View* view, PostProcessParameters* parameters, f32 depth, const ObjectReference& object, RenderWorld* world);

    RenderWorld* Get(u32 i) { return m_worlds[i]; }

private:
    Vector<RenderWorld*> m_worlds;
};

// What is drawn, and how
struct RenderContext {
    enum Pass {
        Pass_Depth,
        Pass_Opaque,
        Pass_Transparent,
        Pass_Unk3,
        Pass_FrontLight,
        Pass_BackLight,
        Pass_2D,
        Pass_Fluid,
        Pass_ReflectionMask,
        Pass_Reflection,
        Pass_Light,
        Pass_Count
    };

    RenderContext(RenderList* list)
        : m_screenSize(MakeVec4(0.0f, 0.0f, 0.0f, 0.0f)), m_clearColor(0.0f, 0.0f, 0.0f, 1.0f), m_list(list), m_pass(Pass_Transparent), m_mask(1 << Pass_Transparent),
          m_first(0), m_current(0), m_last(list->GetSize()), m_clears(0), m_isReversed(0), m_unk40(0)
    {
    }
    RenderContext()
        : m_screenSize(MakeVec4(0.0f, 0.0f, 0.0f, 0.0f)), m_clearColor(0.0f, 0.0f, 0.0f, 1.0f), m_list(NULL), m_pass(Pass_Transparent), m_mask(1 << Pass_Transparent),
          m_first(0), m_current(0), m_last(0), m_clears(0), m_isReversed(0), m_unk40(0)
    {
    }

    RenderContext(const RenderContext& x)
        : m_screenSize(x.m_screenSize), m_clearColor(x.m_clearColor), m_list(x.m_list), m_pass(x.m_pass), m_mask(x.m_mask), m_first(x.m_first), m_current(x.m_current),
          m_last(x.m_last), m_clears(x.m_clears), m_isReversed(x.m_isReversed), m_unk40(x.m_unk40)
    {
    }
    void SetPass(Pass pass)
    {
        m_pass = pass;
        m_mask = 1 << pass;
    }

    Vec4 m_screenSize;
    Color m_clearColor;
    RenderList* m_list;
    Pass m_pass;
    u32 m_mask;  // for the primitives' flags
    u32 m_first;
    u32 m_current;
    u32 m_last;
    bbool m_clears;
    bbool m_isReversed;
    bbool m_unk40;
};

// Sets how all things of a pass are drawn. The names are guesses
class RenderPass {
public:
    virtual ~RenderPass() {}
    virtual void Begin(const RenderContext& context, bbool unk);
    virtual void End(const RenderContext& context, bbool unk);
    // While something else is drawn in between
    virtual void Resume(const RenderContext& context, bbool unk);
    virtual void Suspend(const RenderContext& context, bbool unk);
};

class DepthPass : public RenderPass {
public:
    virtual void Begin(const RenderContext& context, bbool unk);
    virtual void End(const RenderContext& context, bbool unk);
};

class TransparentPass : public RenderPass {
public:
    virtual void Begin(const RenderContext& context, bbool unk);
    virtual void End(const RenderContext& context, bbool unk);
    virtual void Resume(const RenderContext& context, bbool unk);
    virtual void Suspend(const RenderContext& context, bbool unk);
};

class OpaquePass : public RenderPass {
public:
    virtual void Begin(const RenderContext& context, bbool unk);
};

class LightMaskPass : public RenderPass {
public:
    virtual void Begin(const RenderContext& context, bbool unk);
};

class ReflectionMaskPass : public RenderPass {
public:
    virtual void Begin(const RenderContext& context, bbool unk);
    virtual void End(const RenderContext& context, bbool unk);
};

class ReflectionPass : public RenderPass {
public:
    virtual void Begin(const RenderContext& context, bbool unk);
    virtual void End(const RenderContext& context, bbool unk);
    virtual void Resume(const RenderContext& context, bbool unk);
};

class FluidPass : public RenderPass {
public:
    virtual void Begin(const RenderContext& context, bbool unk);
    virtual void End(const RenderContext& context, bbool unk);
};

class LightPass : public RenderPass {
public:
    virtual void Begin(const RenderContext& context, bbool unk);
    virtual void End(const RenderContext& context, bbool unk);
};

// The matrices of the camera, on a stack. The names are guesses
class CameraMatrices {
public:
    void Push();
    void Pop();
    void SetView(const Matrix44& x);
};

// Moves a texture over a surface
struct TextureAnimation {
    enum Flag {
        Flag_Move = 0x1,
        Flag_Rotate = 0x2,
        Flag_FixedAngle = 0x8
    };

    u32 m_frame;  // the last one it was moved in
    Vec2 m_position;
    Vec2 m_center;
    u32 m_flags;
    Vec2 m_speed;
    f32 m_rotationSpeed;
    f32 m_angle;
    Vec2 m_scale;
};

// Four numbers that start with 0
struct Vec4Value {
    Vec4Value() : m_x(0.0f), m_y(0.0f), m_z(0.0f), m_w(0.0f) {}

    void Set(f32 x, f32 y, f32 z, f32 w)
    {
        m_x = x;
        m_y = y;
        m_z = z;
        m_w = w;
    }

    f32 m_x, m_y, m_z, m_w;
};

// What the shaders need to draw a fog box
struct FogBoxVertexValues {
    Vec4Value m_center;
    Vec4Value m_depth;
    Vec4Value m_density;
};
struct FogBoxPixelValues {
    Vec4Value m_size;
    Vec4Value m_color;
};

template <>
void ConstructElements(FogBox* data, u32 first, u32 last);

// The one for a view, and all that there are
class FogBoxes {
public:
    static const u32 c_maxDrawnCount = 2;

    FogBoxes();
    ~FogBoxes() {}

    void AddFogBox(const FogBox& x);
    void RemoveFogBoxes();
    void Unk25071C();
    // For the fog boxes that have been chosen
    void GetShaderValues(f32 density, f32 angle, f32 depth, Vector<FogBoxVertexValues>& vertexValues,
                         Vector<FogBoxPixelValues>& pixelValues, Vector<u32>& indices) const;

private:
    bbool m_unk0;
    bbool m_unk4;
    FogBox m_current;
    SmallVector<FogBox, 1, 5> m_boxes;
    SmallVector<u32, 1, 5> m_indices;  // the boxes to draw
    Vector<u32> m_unk104;
};

struct ScreenRectangle {
    ScreenRectangle() : m_position(Vec2::c_zero), m_size(Vec2::c_zero) {}
    ScreenRectangle(const Vec2& position, const Vec2& size) : m_position(position), m_size(size) {}

    Vec2 m_position;
    Vec2 m_size;
};

// Has a place of its own
class PlacedPrimitive : public Primitive {
public:
    const Vec3& GetPosition() const { return m_position; }

private:
    u8 m_unk30[0x3C];
    Vec3 m_position;
};

// Vertices of one of two formats, for MeshWriter
class VertexArray {
public:
    enum Format {
        Format_PCT = 0x5,
        Format_Unk7 = 0x7
    };

    VertexArray(s32 format, u32 count);
    ~VertexArray();

private:
    struct Vertex {
        Vertex() {}

        Vec3 m_position;
        ColorInteger m_color;
        u32 m_unk10;
    };

    u32 m_unk0;
    void* m_data;
    u32 m_unk8;
    u32 m_count;
    s32 m_format;
    u32 m_unk14;
};

// Writes the vertices of a mesh
class MeshWriter {
public:
    void* Lock();
    void Unlock();
    void Init(Mesh* mesh, u32 unk);
    u32 GetSize() const { return m_count * m_mesh->GetVertexBuffer()->GetStride(); }

private:
    Mesh* m_mesh;
    u32 m_unk4;
    u32 m_count;
    u32 m_unkC;
    u32 m_unk10;
    u32 m_unk14;
};

struct ImageSize;

struct LockedTexture {
    u32 m_stride;
    void* m_data;
};

// Draws everything. The parts that depend on the console are in a derived class
class GfxAdapter : public Singleton<GfxAdapter> {
public:
    // How many parts a surface has. There is a buffer with the vertices for each
    static const u32 c_gridCount = 11;

    GfxAdapter();
    virtual ~GfxAdapter();
    virtual void Unk0C() {}
    virtual void DestroyBuffers();
    // Only the part of the screen that the camera uses is drawn to
    virtual void SetClipArea(const Camera& camera);
    virtual void Clear(u32 flags, f32 r, f32 g, f32 b, f32 a) {}
    virtual void ClearView(View* view);
    // From the screen to the world
    virtual void Unproject2D(const Vec2& position, f32 depth, Vec2& result, bbool unk) {}
    // From the world to the screen
    virtual void Project2D(const Vec3& position, Vec3& result) {}
    virtual void Unk28() {}
    virtual CameraMatrices* GetMatrices() { return NULL; }
    virtual void SetViewport(u32 width, u32 height) {}
    virtual void Unk34() {}
    virtual void Unk38() {}
    virtual void Unk3C() {}
    virtual void Unk40() {}
    virtual void Unk44() {}
    virtual bbool LoadTexture(Texture* texture, const Path& path) { return 0; }
    virtual void Shutdown();
    virtual void Begin2D() {}
    virtual void End2D() {}
    virtual void Unk58() {}
    virtual void SetBlending(u32 x) {}
    virtual void Unk60(bbool x) {}
    virtual void Unk64() {}
    virtual void SetAlphaTest(bbool enabled, bbool writesDepth)
    {
        EnableAlphaTest(enabled);
        EnableDepthWrite(writesDepth);
    }
    virtual void SetAlphaTest(bbool enabled, bbool writesDepth, f32 reference, f32 unk)
    {
        EnableAlphaTest(enabled);
        EnableDepthWrite(writesDepth);
        SetAlphaReference(reference, unk);
    }
    virtual void SetAlphaTest(bbool enabled, bbool writesDepth, u32 function, f32 reference, f32 unk)
    {
        EnableAlphaTest(enabled);
        EnableDepthWrite(writesDepth);
        SetAlphaFunction(function);
        SetAlphaReference(reference, unk);
    }
    virtual void EnableDepthWrite(bbool x) {}
    virtual void SetAlphaFunction(u32 x) {}
    virtual void EnableAlphaTest(bbool x) {}
    virtual void Unk80(bbool unk1, bbool unk2) {}
    virtual void Unk84(bbool x) {}
    virtual void SetAlphaReference(f32 reference, f32 unk) {}
    virtual void SetStencil(bbool enabled, u32 function, u32 unk1, u32 unk2, u32 unk3, u32 reference, u32 mask, u32 writeMask) {}
    // Nothing is drawn outside of it. NULL if there is no limit
    virtual void SetClipRectangle(const ScreenArea* area) {}
    virtual void LockTexture(Texture* texture, LockedTexture& locked, u32 level) {}
    virtual void UnlockTexture(Texture* texture) {}
    virtual void SetClipPlane(bbool enabled, f32 x, f32 y, f32 z, f32 w) {}
    virtual void DestroyTextureMemory(Texture* texture) {}
    virtual void UnkA4() {}
    virtual void SetTransform(u32 type, const Matrix44& matrix) {}
    virtual void SetScissor(const ScreenArea& area) {}
    virtual void GetViewport(Viewport& viewport) {}
    virtual bbool UnkB4(const Material* material) { return 0; }
    virtual bbool UnkB8() { return 0; }
    virtual void CreateTextureMemory(Texture* texture, u32 width, u32 height, u32 levels, u32 format, u32 unk1, u32 unk2) {}
    virtual void UnkC0() {}
    // For pictures of the usual formats
    virtual void CreateImageMemory(Texture* texture, const ImageSize& size) {}
    virtual bbool UnkC8() { return 0; }
    virtual bbool UnkCC() { return 0; }
    virtual bbool SetImage(const void* data, const ImageSize& size, Texture* texture, bbool isPng, u32 dataSize, u32 unk1, u32 unk2) { return 0; }
    virtual bbool UnkD4() { return 0; }
    virtual void SetTexture(u32 index, Texture* texture, bbool unk) {}
    virtual void UnkDC() {}
    virtual f32 UnkE0() { return 0.0f; }
    virtual f32 UnkE4() { return 0.0f; }
    virtual void UnkE8() {}
    virtual void UnkEC() {}
    virtual void UnkF0() {}
    virtual void InitTarget(RenderTarget* target) {}
    virtual void ResizeTarget(RenderTarget* target, const s32* size) {}
    virtual void BeginTarget(RenderTarget* target) {}
    virtual void EndTarget(RenderTarget* target) {}
    virtual void ReleaseTarget(RenderTarget* target) {}
    virtual bbool Unk108() { return 0; }
    virtual void Unk10C() {}
    virtual void* BeginTextureTarget(Texture* texture) { return NULL; }
    virtual void EndTextureTarget(Texture* texture, void* previous) {}
    virtual void Unk118() {}
    virtual void Unk11C() {}
    virtual void Unk120() {}
    virtual void BeginFrame();
    virtual void EndFrame();
    virtual void BeginView();
    virtual void EndView() {}
    virtual void Unk134(View* view) {}
    virtual void Unk138(View* view) {}
    virtual void Unk13C(View* view) {}
    virtual void Unk140(View* view) {}
    virtual bbool Unk144() { return 0; }
    virtual void WaitForGpu() {}
    virtual bbool Unk14C() { return 1; }
    virtual void Unk150() {}
    virtual bbool IsDeviceLost() { return 0; }
    virtual bbool OnSizeChanged() { return 1; }
    virtual bbool Unk15C() { return 0; }
    virtual bbool Unk160() { return 0; }
    virtual bbool Unk164() { return 0; }
    virtual bbool Unk168() { return 0; }
    virtual bbool Unk16C() { return 0; }
    virtual bbool Unk170() { return 0; }
    virtual u32 GetTargetWidth() { return 0; }
    virtual u32 GetTargetHeight() { return 0; }
    virtual bbool Unk17C() { return 0; }
    virtual bbool Unk180() { return 0; }
    virtual void CaptureView() {}
    virtual void DrawCapturedView(View* view) {}
    virtual void Unk18C() {}
    virtual String8 GetName() const = 0;
    virtual void ReleaseShader(Shader* shader) {}
    virtual bbool Unk198() { return 0; }
    virtual void Unk19C() {}
    virtual void Unk1A0() {}
    virtual bbool Unk1A4() { return 0; }
    virtual bbool Unk1A8() { return 0; }
    virtual Unk1ACResult Unk1AC() { return Unk1ACResult(); }
    virtual bbool Unk1B0() { return 0; }
    virtual bbool Unk1B4() { return 0; }
    virtual bbool Unk1B8() { return 0; }
    virtual void Unk1BC() {}
    virtual bbool Unk1C0() { return 0; }
    virtual bbool Unk1C4() { return 0; }
    virtual void Unk1C8() {}
    virtual void Unk1CC() {}
    virtual void SetFieldOfView(f32 x) {}
    virtual void Unk1D4() {}
    virtual void Unk1D8() {}
    virtual void Unk1DC() {}
    virtual void Unk1E0() {}
    virtual void Unk1E4() {}
    virtual void Unk1E8() {}
    virtual void DrawFluid(const Vector<FluidPatch>& patches, u32 texture) {}
    virtual void Unk1F0() {}
    virtual void Unk1F4() {}
    virtual void DrawTextures(const TextureReference* textures, u32 count) {}
    virtual void Unk1FC() {}
    virtual void Unk200() {}
    virtual void Unk204() {}
    virtual void Unk208() {}
    virtual void CreateVertexMemory(VertexBuffer* buffer) {}
    virtual void DestroyVertexMemory(VertexBuffer* buffer) {}
    virtual void LockVertexMemory(VertexBuffer* buffer, void*& data, u32 offset, u32 size, u32 mode) {}
    virtual void UnlockVertexMemory(VertexBuffer* buffer) {}
    virtual void FlushVertexMemory(VertexBuffer* buffer, u32 offset, u32 size) {}
    virtual void SetIndexBuffer(IndexBuffer* buffer) {}
    virtual void CreateIndexMemory(IndexBuffer* buffer) {}
    virtual void DestroyIndexMemory(IndexBuffer* buffer) {}
    virtual void LockIndexMemory(IndexBuffer* buffer, u16*& data) {}
    virtual void UnlockIndexMemory(IndexBuffer* buffer) {}
    virtual void SetVertexBuffer(VertexBuffer* buffer) {}
    virtual void DrawPrimitives(u32 type, u32 first, u32 count) {}
    virtual void Unk23C() {}
    // The progress is how much of each character is shown in the other color
    virtual void SetFontShader(bbool unk, bbool hasOutline, const Vec4& parameters, const Color& outlineColor, bbool hasProgress,
                               const Color& progressColor)
    {
    }
    virtual void Unk244() {}
    virtual const Matrix44& GetViewMatrix() { return *static_cast<const Matrix44*>(NULL); }
    virtual void DrawPostProcess(PostProcessParameters& parameters) {}
    virtual void Unk250() {}
    virtual void BlurFrontLight(u32 size, u32 quality) {}
    virtual void BlurBackLight(u32 size, u32 quality) {}
    virtual void Unk25C() {}
    virtual void Unk260() {}
    virtual bbool Unk264() { return 0; }
    virtual void Unk268() {}
    virtual void Unk26C() {}
    virtual void BeginMarker(const char* name, u32 unk) {}
    virtual void EndMarker(u32 unk) {}
    virtual void BeginPass(u32 type) {}
    virtual void EndPass(u32 type) {}
    virtual void DrawTarget(f32 unk, const Vec2& position) {}
    virtual void ResolveTarget(u32 target) {}
    virtual bbool Unk288(u32& unk1, u32& unk2, u32& unk3)
    {
        unk1 = unk2 = unk3 = 0;
        return 0;
    }
    virtual void Unk28C() {}
    virtual Color Unk290() { return Color::Black(); }
    virtual void Unk294() {}
    virtual void SetColorMask(u32 x) {}
    virtual void Unk29C(bbool x) {}
    virtual void Unk2A0() {}
    virtual void Unk2A4() {}
    virtual void Unk2A8() {}
    virtual void Unk2AC() {}
    virtual void Unk2B0() {}
    virtual void ApplyAlphaTest();
    virtual void DisableAlphaTest();
    virtual void ApplyParameters(const Color& color) {}
    virtual void Unk2C0() {}
    virtual void SetUnk62C(u32 x) { m_unk62C = x; }
    virtual void Unk2C8() {}
    virtual void Unk2CC(const Material& material) {}
    virtual void Unk2D0() {}
    virtual void Unk2D4(const Material& material) {}
    virtual void Unk2D8() {}
    virtual void Unk2DC() {}
    virtual void Unk2E0() {}
    virtual void Unk2E4() {}
    virtual void Lock() {}
    virtual void Unlock() {}

    void SetStats(bbool x) { m_stats = x; }
    f32 GetFramesPerSecond() const { return m_framesPerSecond; }
    u32 GetWidth() const { return m_width; }
    u32 GetHeight() const { return m_height; }
    u32 GetScreenWidth() const { return m_screenWidth; }
    u32 GetScreenHeight() const { return m_screenHeight; }
    void SetBackground(const Color& x) { m_background = x; }
    bbool GetUnk464() const { return m_unk464; }
    void SetAlphaState(bbool enabled, bbool writesDepth)
    {
        m_alphaTest = enabled;
        m_writesDepth = writesDepth;
    }
    void SetAlphaState(bbool enabled, bbool writesDepth, f32 reference)
    {
        m_alphaTest = enabled;
        m_writesDepth = writesDepth;
        m_alphaReference = reference;
    }

    RenderTarget* CreateTarget();
    void DestroyTarget(RenderTarget* target);
    static void MakeLookAt(Matrix44& result, const Vec3& position, const Vec3& target, const Vec3& up);
    static void MakePerspective(Matrix44& result, f32 fieldOfView, f32 aspectRatio, f32 near, f32 far);
    void SetSize(u32 width, u32 height);
    static String8 GetSizeText(u32 width, u32 height);
    void Unk1DBD3C(View* view);
    void UpdatePixelSize(PixelTarget* target);
    // The part of the picture that is drawn to
    void SetScreenSize(u32 width, u32 height)
    {
        m_screenWidth = width;
        m_screenHeight = height;
    }
    void SetScreenPosition(u32 x, u32 y)
    {
        m_screenX = x;
        m_screenY = y;
    }
    void SetReflectionCamera();
    bbool Unk1DC2C8(View* view);
    void Unk1DC36C(View* view);
    void Unk1DC3BC(View* view);
    void Unk1DC8EC(View* view);
    void Unk1DD080(View* view);
    void DrawTargetPreview();
    void Draw2D(View* view);
    void UpdateTextureMatrix(TextureAnimation& animation, Matrix44& matrix);
    // From the world to the screen, and back
    void Project(Vec3& result, const Vec3& position, const Viewport& viewport, const Matrix44& matrix);
    void Unproject(Vec3& result, const Vec3& position, const Viewport& viewport, const Matrix44& matrix);
    void AddMesh(void* views, PlacedPrimitive* primitive, const ObjectReference& object, RenderWorld* world);
    VertexBuffer* CreateVertexBuffer(u32 count, u32 format, u32 stride, bbool isDynamic, u32 unk);
    IndexBuffer* CreateIndexBuffer(u32 count, u32 unk);
    void DestroyVertexBuffer(VertexBuffer* buffer);
    void DestroyLater(VertexBuffer* buffer, s32 frames);
    void DestroyLater(IndexBuffer* buffer, s32 frames);
    void Unk1DDF94();
    IndexBuffer* CreateGridIndices(u32 width, u32 height);
    VertexBuffer* CreateGridVertices(u32 width, u32 height);
    void CreateGrids();
    void DestroyGrids();
    // The size is changed to one that there is
    IndexBuffer* GetGridIndices(u32& width, u32& height);
    VertexBuffer* GetGridVertices(u32& width, u32& height);
    IndexBuffer* GetQuadIndices();
    void Draw(RenderContext& context);
    void ResolveMasks(const RenderContext& context, const MaskResolver& resolver);
    void DrawItem(const RenderContext& context, const RenderItem& item, f32 cameraDepth);
    // The one with the highest depth is used
    void SetClearColor(const Color& color, f32 depth);
    void SetFrontLightColor(const Color& color, f32 depth);
    void SetBackLightColor(const Color& color, f32 depth);
    void SetParameters(const PrimitiveParameters* x, const RenderContext& context);
    void ApplyFog(const Material& material);
    void Unk1DF270(const Material& material);
    void Unk1DF280(const Material& material);
    void UpdatePlanes(const Matrix44& matrix, Camera& camera);

    static bbool s_noLight;

    ShaderManager m_shaders;
    u32 m_unk2E4;
    u32 m_unk2E8;
    u32 m_unk2EC;
    u32 m_unk2F0;
    u32 m_unk2F4;
    u32 m_unk2F8;
    u32 m_unk2FC;
    u32 m_unk300;
    u32 m_unk304;
    u32 m_unk308;
    Color m_unk30C;
    FogBoxes m_fogBoxes;
    LightList m_lights;
    u32 m_unk44C;
    u32 m_unk450;
    IndexBuffer* m_quadIndices;
    u32 m_quadIndexCount;
    u32 m_unk45C;
    u32 m_unk460;
    bbool m_unk464;
    u32 m_unk468;
    bbool m_writesDepth;
    bbool m_alphaTest;
    f32 m_alphaReference;
    bool m_unk478;
    RenderTargetList* m_renderTargets;
    ScreenRectangle m_screen;
    f32 m_unk490;
    bbool m_isPaused;
    bbool m_hasMasks;
    u32 m_unk49C;
    VertexBufferManager m_buffers;
    IndexBuffer** m_gridIndices;
    VertexBuffer** m_gridVertices;
    u32 m_unk51C;
    TextureReference m_targets[11];
    u32 m_target;
    u32 m_unk550;
    // Of what is drawn now
    f32 m_depth;  // from the camera
    f32 m_distance;
    f32 m_itemDepth;
    u32 m_unk560;
    u32 m_unk564;
    u32 m_unk568;
    u32 m_unk56C;
    u32 m_unk570;
    u32 m_unk574;
    u32 m_screenWidth;
    u32 m_screenHeight;
    u32 m_screenX;
    u32 m_screenY;
    u32 m_width;
    u32 m_height;
    u32 m_unk590;
    u32 m_unk594;
    WorldList m_worlds;
    RenderPass* m_passes[RenderContext::Pass_Count];
    RenderPass m_defaultPass;
    DepthPass m_depthPass;
    TransparentPass m_transparentPass;
    OpaquePass m_opaquePass;
    LightMaskPass m_lightMaskPass;
    ReflectionMaskPass m_reflectionMaskPass;
    ReflectionPass m_reflectionPass;
    FluidPass m_fluidPass;
    LightPass m_lightPass;
    Vector<u32> m_unk5F4;
    u32 m_unk600;
    u32 m_unk604;
    bbool m_hasDepthPass;
    Color m_fogColor;
    Color m_unk61C;
    u32 m_unk62C;
    const PrimitiveParameters* m_parameters;
    PrimitiveParameters m_defaultParameters;
    bbool m_hasReflection;
    u32 m_unk65C;
    u32 m_unk660;
    u32 m_unk664;
    u32 m_unk668;
    u32 m_unk66C;
    f32 m_framesPerSecond;
    bbool m_stats;
    bbool m_unk678;
    u8 m_unk67C[0xC];
    RenderContext m_frontLight;
    RenderContext m_backLight;
    Color m_background;
    Color m_defaultFrontLightColor;
    Color m_defaultBackLightColor;
    Color m_clearColor;
    f32 m_clearColorDepth;
    Color m_frontLightColor;
    f32 m_frontLightDepth;
    Color m_backLightColor;
    f32 m_backLightDepth;
    bbool m_clearsFrontLight;
    bbool m_clearsBackLight;
    u32 m_frontLightBlur;
    u32 m_backLightBlur;
    u32 m_unk78C;
    f32 m_unk790;
};

}  // namespace engine

#endif  // ENGINE_GFX_ADAPTER_H
