#include "GfxAdapter.h"

#include "MaskResolver.h"
#include "PostEffects.h"

#include <math.h>

namespace engine {

struct GridSize {
    u32 m_width;
    u32 m_height;
};

static const GridSize s_gridSizes[GfxAdapter::c_gridCount] = {{1, 1}, {2, 2}, {4, 4}, {8, 2}, {2, 8}, {4, 64}, {64, 4}, {64, 1}, {1, 64}, {64, 2}, {2, 64}};

void DepthPass::Begin(const RenderContext& context, bbool unk)
{
    RenderPass::Begin(context, unk);
    GfxAdapter* gfx = GetGfx();
    gfx->SetColorMask(0xFF);
    gfx->Unk29C(1);
    gfx->SetAlphaState(1, 1, 0.0001f);
    gfx->SetAlphaTest(1, 1, 2, 0.0001f, 0.0f);
    gfx->Unk80(0, 0);
}

void DepthPass::End(const RenderContext& context, bbool unk)
{
    RenderPass::End(context, unk);
    GfxAdapter* gfx = GetGfx();
    gfx->Unk29C(0);
    gfx->SetColorMask(1);
    gfx->SetAlphaState(1, 0, 0.0f);
    gfx->SetAlphaTest(1, 0, 4, 0.0f, 0.0f);
    gfx->Unk80(1, 1);
}

void TransparentPass::Begin(const RenderContext& context, bbool unk)
{
    RenderPass::Begin(context, unk);
    GfxAdapter* gfx = GetGfx();
    gfx->SetAlphaState(1, 0);
    gfx->SetAlphaTest(1, 0, 4, gfx->m_alphaReference, 0.0f);
}

void TransparentPass::End(const RenderContext& context, bbool unk)
{
    RenderPass::End(context, unk);
    GfxAdapter* gfx = GetGfx();
    gfx->SetAlphaState(0, 0);
    gfx->SetAlphaTest(0, 0);
}

void TransparentPass::Resume(const RenderContext& context, bbool unk)
{
    RenderPass::Resume(context, unk);
    GfxAdapter* gfx = GetGfx();
    gfx->SetAlphaState(1, 0);
    gfx->SetAlphaTest(1, 0, 4, gfx->m_alphaReference, 0.0f);
}

void TransparentPass::Suspend(const RenderContext& context, bbool unk)
{
    RenderPass::Suspend(context, unk);
    GfxAdapter* gfx = GetGfx();
    gfx->SetAlphaState(0, 0);
    gfx->ApplyAlphaTest();
}

void OpaquePass::Begin(const RenderContext& context, bbool unk)
{
    RenderPass::Begin(context, unk);
    GfxAdapter* gfx = GetGfx();
    gfx->SetAlphaState(1, 1);
    gfx->SetAlphaTest(1, 1, 4, gfx->m_alphaReference, 0.0f);
}

void LightMaskPass::Begin(const RenderContext& context, bbool unk)
{
    RenderPass::Begin(context, unk);
    GfxAdapter* gfx = GetGfx();
    gfx->SetAlphaState(0, 0);
    gfx->ApplyAlphaTest();
}

void FluidPass::Begin(const RenderContext& context, bbool unk)
{
    RenderPass::Begin(context, unk);
    GfxAdapter* gfx = GetGfx();
    gfx->SetAlphaState(0, 0);
    gfx->ApplyAlphaTest();
}

void FluidPass::End(const RenderContext& context, bbool unk)
{
    RenderPass::End(context, unk);
}

void ReflectionPass::Begin(const RenderContext& context, bbool unk)
{
    RenderPass::Begin(context, unk);
    GfxAdapter* gfx = GetGfx();
    gfx->SetAlphaState(0, 0);
    gfx->ApplyAlphaTest();
    gfx->SetStencil(1, 3, 1, 1, 1, 1, 1, 1);
}

void ReflectionPass::Resume(const RenderContext& context, bbool unk)
{
    RenderPass::Resume(context, unk);
    GfxAdapter* gfx = GetGfx();
    gfx->SetAlphaState(0, 0);
    gfx->ApplyAlphaTest();
    gfx->SetStencil(1, 3, 1, 1, 1, 1, 1, 1);
}

void ReflectionPass::End(const RenderContext& context, bbool unk)
{
    RenderPass::End(context, unk);
    GfxAdapter* gfx = GetGfx();
    gfx->SetAlphaState(0, 0);
    gfx->ApplyAlphaTest();
    gfx->SetStencil(0, 1, 1, 1, 1, 1, 1, 1);
}

void ReflectionMaskPass::Begin(const RenderContext& context, bbool unk)
{
    RenderPass::Begin(context, unk);
    GfxAdapter* gfx = GetGfx();
    gfx->SetColorMask(0xFF);
    gfx->Unk29C(1);
    gfx->Clear(4, 0.0f, 0.0f, 0.0f, 0.0f);
    gfx->SetAlphaState(0, 0);
    gfx->Unk80(0, 0);
    gfx->SetStencil(1, 8, 3, 3, 3, 1, 1, 1);
}

void ReflectionMaskPass::End(const RenderContext& context, bbool unk)
{
    RenderPass::End(context, unk);
    GfxAdapter* gfx = GetGfx();
    gfx->Unk29C(0);
    gfx->SetColorMask(1);
}

void LightPass::Begin(const RenderContext& context, bbool unk)
{
    RenderPass::Begin(context, unk);
    GfxAdapter* gfx = GetGfx();
    gfx->SetAlphaState(0, 0);
    gfx->ApplyAlphaTest();
    gfx->m_unk78C = 0;
}

void LightPass::End(const RenderContext& context, bbool unk)
{
    RenderPass::End(context, unk);
    GfxAdapter* gfx = GetGfx();
    gfx->Begin2D();
    gfx->Unk250();
    gfx->End2D();
}

static const PrimitiveParameters s_defaultParameters;

GfxAdapter::GfxAdapter()
    : m_unk460(0),
      m_unk5F4(),
      m_unk600(0),
      m_unk604(2),
      m_hasDepthPass(0),
      m_parameters(NULL),
      m_defaultParameters(s_defaultParameters),
      m_background(1.0f, 0.0f, 0.0f, 0.0f),
      m_defaultFrontLightColor(1.0f, 0.5f, 0.5f, 0.5f),
      m_defaultBackLightColor(1.0f, 0.0f, 0.0f, 0.0f),
      m_unk78C(0),
      m_unk790(16.0f)
{
    m_clearColor = m_background;
    m_frontLightColor = m_defaultFrontLightColor;
    m_backLightColor = m_defaultBackLightColor;
    m_clearColorDepth = -FLT_MAX;
    m_frontLightDepth = -FLT_MAX;
    m_backLightDepth = -FLT_MAX;
    m_clearsFrontLight = 1;
    m_clearsBackLight = 1;
    m_frontLightBlur = 0;
    m_backLightBlur = 0;
    m_unk560 = 0;
    m_screenWidth = 0;
    m_screenHeight = 0;
    m_screenX = 0;
    m_screenY = 0;
    m_width = 0;
    m_height = 0;
    m_unk590 = 0;
    m_unk594 = 0;
    m_unk49C = 0;
    m_renderTargets = NULL;
    m_hasMasks = 1;
    m_unk468 = 0;
    SetAlphaState(0, 0, 0.0f);
    m_unk478 = 1;
    m_gridIndices = new (MemoryId_AfterFx) IndexBuffer*[c_gridCount];
    m_gridVertices = new (MemoryId_AfterFx) VertexBuffer*[c_gridCount];
    FillMemory(m_gridIndices, 0, c_gridCount * sizeof(*m_gridIndices));
    FillMemory(m_gridVertices, 0, c_gridCount * sizeof(*m_gridVertices));
    m_unk450 = 0;
    m_quadIndices = NULL;
    m_quadIndexCount = 0;
    m_target = 2;
    m_unk51C = 0;
    m_unk45C = 0;
    m_unk464 = 0;
    m_unk490 = 0.0f;
    m_unk2E4 = 0;
    m_unk2E8 = 0;
    m_unk2EC = 0;
    m_unk2F0 = 0;
    m_unk2F4 = 0;
    m_unk2F8 = 0;
    m_unk2FC = 0;
    m_unk300 = 0;
    m_unk304 = 0;
    m_unk308 = 0;
    m_unk550 = 0;
    m_depth = 0.0f;
    m_distance = 0.0f;
    m_itemDepth = 0.0f;
    m_isPaused = 0;
    m_unk65C = 0;
    m_unk62C = 0;
    m_hasReflection = 0;
    m_unk664 = 0;
    m_unk668 = 0;
    m_unk66C = 0;
    m_unk61C = Color::Zero();
    m_unk30C = Color::Zero();
    m_unk44C = 0;
    m_framesPerSecond = 60.0f;
    m_stats = 1;
    m_unk678 = 0;
    for (u32 i = 0; i < RenderContext::Pass_Count; ++i)
        m_passes[i] = &m_defaultPass;
    m_passes[RenderContext::Pass_Opaque] = &m_opaquePass;
    m_passes[RenderContext::Pass_Depth] = &m_depthPass;
    m_passes[RenderContext::Pass_Transparent] = &m_transparentPass;
    m_passes[RenderContext::Pass_BackLight] = &m_lightMaskPass;
    m_passes[RenderContext::Pass_FrontLight] = &m_lightMaskPass;
    m_passes[RenderContext::Pass_ReflectionMask] = &m_reflectionMaskPass;
    m_passes[RenderContext::Pass_Reflection] = &m_reflectionPass;
    m_passes[RenderContext::Pass_Fluid] = &m_fluidPass;
    m_passes[RenderContext::Pass_Light] = &m_lightPass;
    m_unk564 = 0;
    m_unk56C = 0;
    m_unk568 = 0;
    m_unk570 = 0;
}

// Sets the four rows
static inline void SetMatrix(Matrix44& result,
    f32 xx, f32 xy, f32 xz, f32 xw,
    f32 yx, f32 yy, f32 yz, f32 yw,
    f32 zx, f32 zy, f32 zz, f32 zw,
    f32 wx, f32 wy, f32 wz, f32 ww)
{
    Vec4 row;
    row.m_x = xx;
    row.m_y = xy;
    row.m_z = xz;
    row.m_w = xw;
    result.m_rows[0] = MakeVec4(row.m_x, row.m_y, row.m_z, row.m_w);
    row.m_x = yx;
    row.m_y = yy;
    row.m_z = yz;
    row.m_w = yw;
    result.m_rows[1] = MakeVec4(row.m_x, row.m_y, row.m_z, row.m_w);
    row.m_x = zx;
    row.m_y = zy;
    row.m_z = zz;
    row.m_w = zw;
    result.m_rows[2] = MakeVec4(row.m_x, row.m_y, row.m_z, row.m_w);
    row.m_x = wx;
    row.m_y = wy;
    row.m_z = wz;
    row.m_w = ww;
    result.m_rows[3] = MakeVec4(row.m_x, row.m_y, row.m_z, row.m_w);
}

void GfxAdapter::MakeLookAt(Matrix44& result, const Vec3& position, const Vec3& target, const Vec3& up)
{
    Vec3 back;
    back.m_x = position.m_x - target.m_x;
    back.m_y = position.m_y - target.m_y;
    back.m_z = position.m_z - target.m_z;
    back.Normalize();
    Vec3 right;
    right.SetCross(up, back);
    right.Normalize();
    Vec3 top;
    top.SetCross(back, right);
    SetMatrix(result,
        right.m_x, top.m_x, back.m_x, 0.0f,
        right.m_y, top.m_y, back.m_y, 0.0f,
        right.m_z, top.m_z, back.m_z, 0.0f,
        -Dot(right, position), -Dot(top, position), -Dot(back, position), 1.0f);
}

void GfxAdapter::MakePerspective(Matrix44& result, f32 fieldOfView, f32 aspectRatio, f32 near, f32 far)
{
    f32 depth = far / (near - far);
    f32 height = 1.0f / f32(tan(0.5f * fieldOfView));
    SetMatrix(result,
        height / aspectRatio, 0.0f, 0.0f, 0.0f,
        0.0f, height, 0.0f, 0.0f,
        0.0f, 0.0f, depth, -1.0f,
        0.0f, 0.0f, depth * near, 0.0f);
}

void GfxAdapter::SetClipArea(const ClipArea& area)
{
    Vec2 min = area.m_area.GetMin();
    Vec2 max = area.m_area.GetMax();
    ScreenArea screenArea;
    screenArea.m_left = min.m_x * m_screenWidth;
    screenArea.m_top = min.m_y * m_screenHeight;
    screenArea.m_right = max.m_x * m_screenWidth;
    screenArea.m_bottom = max.m_y * m_screenHeight;
    SetScissor(screenArea);
}

void GfxAdapter::DestroyBuffers()
{
    delete[] m_gridIndices;
    m_gridIndices = NULL;
    delete[] m_gridVertices;
    m_gridVertices = NULL;
}

void GfxAdapter::Shutdown()
{
    m_shaders.Shutdown();
    delete m_renderTargets;
    m_renderTargets = NULL;
}

GfxAdapter::~GfxAdapter()
{
    DestroyBuffers();
}

void GfxAdapter::SetSize(u32 width, u32 height)
{
    if (width != m_width || m_height != height)
    {
        m_width = width;
        m_height = height;
        OnSizeChanged();
    }
    else
    {
        m_width = width;
        m_height = height;
    }
    Vec2 position(0.0f, 0.0f);
    Vec2 size(m_width, m_height);
    m_screen = ScreenRectangle(position, size);
    m_screenWidth = m_width;
    m_screenHeight = m_height;
}

// The game never calls this
String8 GfxAdapter::GetSizeText(u32 width, u32 height)
{
    String8 result;
    result.SetFormat("%ix%i", width, height);
    return result;
}

void GfxAdapter::Unk1DBD3C(View* view)
{
    if (view->m_world == u32(-1))
        return;
    BeginMarker("2D Primitives", 0);
    Begin2D();
    Draw2D(view);
    End2D();
    EndMarker(0);
}

void GfxAdapter::UpdatePixelSize(PixelTarget* target)
{
    target->UpdatePixelSize();
}

void GfxAdapter::BeginFrame()
{
    m_clearColor = m_background;
    m_frontLightColor = m_defaultFrontLightColor;
    m_backLightColor = m_defaultBackLightColor;
    m_clearColorDepth = -FLT_MAX;
    m_frontLightDepth = -FLT_MAX;
    m_clearsFrontLight = 1;
    m_backLightDepth = -FLT_MAX;
    m_clearsBackLight = 1;
    m_parameters = &m_defaultParameters;
    m_buffers.BeginFrame();
}

void GfxAdapter::EndFrame()
{
    m_buffers.EndFrame();
    for (u32 i = 0; i < 2; ++i)
    {
        Vector<View*>& views = View::GetViews(i);
        for (u32 j = 0; j < views.size(); ++j)
        {
            View* view = views[j];
            if (view->m_enabled && (view->IsType(0) || view->IsType(3) || view->IsType(2)))
                m_worlds.Clear(view->m_world);
        }
    }
}

void GfxAdapter::BeginView()
{
    m_clearsFrontLight = 1;
    m_clearsBackLight = 1;
    m_frontLightBlur = 0;
    m_backLightBlur = 0;
    m_unk678 = 0;
}

// Mirrors the picture at the height of the reflection
void GfxAdapter::SetReflectionCamera()
{
    Reflection reflection = View::s_current->m_reflection;
    f32 height = -1.0f * reflection.m_height;
    Matrix44 matrix = GetViewMatrix();
    GetMatrices()->Push();
    Vec4 position = matrix.m_rows[3];
    Vec3 mirrored;
    Vec4 row = matrix.m_rows[1];
    row = -row;
    matrix.m_rows[1] = row;
    mirrored.m_x = position.m_x;
    mirrored.m_y = -1.0f * (2.0f * height - position.m_y);
    mirrored.m_z = position.m_z;
    matrix.SetPosition(mirrored);
    GetMatrices()->SetView(matrix);
    NewVec4 point(0.0f, reflection.m_height, reflection.m_depth, 0.0f);
    NewVec4 normal(0.0f, 1.0f, 0.0f, 0.0f);
    SetClipPlane(1, 0.0f, 1.0f, 0.0f, -1.0f * (normal.m_x * point.m_x + normal.m_y * point.m_y + normal.m_z * point.m_z));
    u32 targetHeight = GetTargetHeight();
    SetViewport(GetTargetWidth(), targetHeight);
}

bbool GfxAdapter::Unk1DC2C8(View* view)
{
    bbool result = 1;
    if (view->m_world != u32(-1))
        result = m_worlds.Get(view->m_world)->IsEmpty();
    return result;
}

void GfxAdapter::ClearView(View* view)
{
    Unk134(view);
    Unk138(view);
}

void GfxAdapter::Unk1DC36C(View* view)
{
    if (view->m_world != u32(-1))
    {
        RenderWorld* world = m_worlds.Get(view->m_world);
        world->m_opaque.Sort();
        world->m_transparent.Sort();
    }
}

static inline Vec4 GetScreenSize(const View* view)
{
    f32 height = view->GetViewport().m_height;
    f32 width = view->GetViewport().m_width;
    return MakeVec4(width, height, 0.0f, 0.0f);
}

static inline RenderContext MakeReversed(Vec4 screenSize, RenderList* list, RenderContext::Pass pass)
{
    RenderContext context(list);
    context.SetPass(pass);
    context.m_isReversed = 1;
    context.m_screenSize = screenSize;
    return context;
}

static inline RenderContext MakeTransparent(Vec4 screenSize, RenderList* list)
{
    RenderContext context(list);
    context.m_screenSize = screenSize;
    return context;
}

// The same things for another pass
static inline RenderContext MakeCleared(const RenderContext& from, RenderContext::Pass pass, const Color& color, bbool unk40)
{
    RenderContext context = from;
    context.SetPass(pass);
    context.m_clears = 1;
    context.m_clearColor = color;
    context.m_unk40 = unk40;
    return context;
}
static inline RenderContext MakeReflection(const RenderContext& from)
{
    RenderContext context = from;
    context.SetPass(RenderContext::Pass_Reflection);
    context.m_clears = 0;
    context.m_unk40 = 1;
    return context;
}
static inline RenderContext MakeFrontLight(const RenderContext& from)
{
    RenderContext context = from;
    context.SetPass(RenderContext::Pass_FrontLight);
    context.m_isReversed = 1;
    return context;
}
static inline RenderContext MakeBackLight(const RenderContext& from)
{
    RenderContext context = from;
    context.SetPass(RenderContext::Pass_BackLight);
    return context;
}

static inline RenderContext Make2D(Vec4 screenSize, RenderList* list)
{
    RenderContext context(list);
    context.SetPass(RenderContext::Pass_2D);
    context.m_screenSize = screenSize;
    return context;
}

static inline RenderContext MakeFluid(RenderList* list, const Color& color)
{
    RenderContext context(list);
    context.SetPass(RenderContext::Pass_Fluid);
    context.m_clears = 1;
    context.m_clearColor = color;
    context.m_unk40 = 1;
    return context;
}

void GfxAdapter::Unk1DC3BC(View* view)
{
    if (view->m_world == u32(-1))
        return;
    RenderList& items = m_worlds.Get(view->m_world)->GetTransparent();
    Vec4 screenSize = GetScreenSize(view);
    bbool isOff = 1;
    const bbool& value = isOff;
    RenderContext context = RenderContext(MakeTransparent(screenSize, &items));
    m_hasReflection = View::s_current->m_reflection.m_frame >= g_engine.m_frame;
    if (m_hasReflection && !value)
    {
        BeginMarker("Reflection Pass", 4);
        RenderContext mask = RenderContext(MakeCleared(context, RenderContext::Pass_ReflectionMask, Color::Zero(), 0));
        RenderContext reflection = RenderContext(MakeReflection(context));
        m_frontLight = MakeFrontLight(context);
        m_backLight = MakeBackLight(context);
        Draw(mask);
        SetReflectionCamera();
        Draw(reflection);
        GetMatrices()->Pop();
        SetViewport(m_screenWidth, m_screenHeight);
        SetClipPlane(0, 0.0f, 0.0f, 0.0f, 0.0f);
        m_clearsFrontLight = 1;
        m_clearsBackLight = 1;
        m_unk678 = 0;
        EndMarker(4);
    }
}

void GfxAdapter::Unk1DC8EC(View* view)
{
    if (view->m_world == u32(-1))
        return;
    RenderList& items = m_worlds.Get(view->m_world)->GetTransparent();
    RenderList& opaqueItems = m_worlds.Get(view->m_world)->GetOpaque();
    if (view->m_capture == 2)
    {
        DrawCapturedView(view);
        return;
    }
    Vec4 screenSize = GetScreenSize(view);
    RenderContext depth = RenderContext(MakeReversed(screenSize, &items, RenderContext::Pass_Depth));
    RenderContext opaque = RenderContext(MakeReversed(screenSize, &opaqueItems, RenderContext::Pass_Opaque));
    RenderContext transparent = RenderContext(MakeTransparent(screenSize, &items));
    Unk13C(view);
    if (m_unk600 > 1)
    {
        DrawTarget(0.0f, Vec2::c_zero);
        Unk140(view);
        return;
    }
    if (!s_noLight)
    {
        RenderContext light = RenderContext(MakeCleared(transparent, RenderContext::Pass_Light, Color::Zero(), 1));
        if (light.m_list->GetFlags() & light.m_mask)
        {
            BeginMarker("Fluid Pass", 5);
            Unk84(1);
            SetViewport(m_screenWidth / 8, m_screenHeight / 8);
            Draw(light);
            SetViewport(m_screenWidth, m_screenHeight);
            Unk84(0);
            EndMarker(5);
        }
    }
    m_frontLight = MakeFrontLight(transparent);
    m_backLight = MakeBackLight(transparent);
    if (m_hasDepthPass)
    {
        SetFieldOfView(20.0f);
        BeginMarker("ZPrePass", 2);
        Draw(depth);
        EndMarker(2);
        SetFieldOfView(80.0f);
    }
    Draw(opaque);
    Draw(transparent);
    if (view->m_capture == 1)
    {
        CaptureView();
        view->m_capture = 2;
    }
    DrawTargetPreview();
    Unk140(view);
}

void GfxAdapter::Unk1DD080(View* view)
{
    u32 index = view->m_world;
    if (index == u32(-1))
        return;
    SetFieldOfView(95.0f);
    PostProcessParameters parameters;
    RenderList& items = m_worlds.Get(index)->GetPostProcesses();
    if (!items.IsEmpty())
    {
        u32 count = items.GetSize();
        for (u32 i = 0; i < count; ++i)
            parameters.Add(*reinterpret_cast<const PostProcessParameters*>(items[i].m_primitive));
        if (parameters.HasEffect60())
        {
            RenderWorld* world = m_worlds.Get(index);
            u32 unk604 = m_unk604;
            RenderContext context = RenderContext(MakeFluid(&world->GetTransparent(), Color(0.5f, 0.5f, 0.5f, 0.5f)));
            if (context.m_list->GetFlags() & context.m_mask)
                Draw(context);
            else
                parameters.DisableEffect60();
            m_unk604 = unk604;
        }
        DrawPostProcess(parameters);
    }
    items.Clear();
    SetFieldOfView(80.0f);
}

void GfxAdapter::DrawTargetPreview()
{
    u32 target = m_target;
    if (target == 4 || target == 5 || target == 9 || target == 10)
    {
        if (!m_targets[target].IsValid())
            ResolveTarget(target);
        DrawTarget(0.0f, Vec2::c_zero);
    }
}

void GfxAdapter::Draw2D(View* view)
{
    u32 index = view->m_world;
    if (index == u32(-1))
        return;
    u32 unk604 = m_unk604;
    m_unk604 = RenderContext::Pass_2D;
    Vec4 screenSize = GetScreenSize(view);
    for (s32 i = 0; i < RenderWorld::c_layerCount; ++i)
    {
        RenderList& items = m_worlds.Get(index)->GetLayer(i);
        items.Sort();
        RenderContext context = RenderContext(Make2D(screenSize, &items));
        for (u32 j = 0; j < items.GetSize(); ++j)
            items[j].m_primitive->Draw(context, *this);
        items.Clear();
    }
    m_unk604 = unk604;
}

// Leaves the last two rows as they are
static inline void SetTextureRotation(Matrix44& matrix, f32 angle)
{
    f32 sin, cos;
    SinCos(cos, sin, angle);
    f32 x = cos;
    f32 y = sin;
    Vec4 row;
    row.m_x = x;
    row.m_y = -y;
    row.m_z = 0.0f;
    row.m_w = 0.0f;
    matrix.m_rows[0] = MakeVec4(row.m_x, row.m_y, row.m_z, row.m_w);
    row.m_x = y;
    row.m_y = x;
    row.m_z = 0.0f;
    row.m_w = 0.0f;
    matrix.m_rows[1] = MakeVec4(row.m_x, row.m_y, row.m_z, row.m_w);
}

static inline void SetIdentityAxes(Matrix44& matrix)
{
    matrix.m_rows[0].m_x = 1.0f;
    matrix.m_rows[0].m_y = 0.0f;
    matrix.m_rows[0].m_z = 0.0f;
    matrix.m_rows[0].m_w = 0.0f;
    matrix.m_rows[1].m_x = 0.0f;
    matrix.m_rows[1].m_y = 1.0f;
    matrix.m_rows[1].m_z = 0.0f;
    matrix.m_rows[1].m_w = 0.0f;
    matrix.m_rows[2].m_x = 0.0f;
    matrix.m_rows[2].m_y = 0.0f;
    matrix.m_rows[2].m_z = 1.0f;
    matrix.m_rows[2].m_w = 0.0f;
}

void GfxAdapter::UpdateTextureMatrix(TextureAnimation& animation, Matrix44& matrix)
{
    if (!animation.m_flags)
        return;
    matrix.SetIdentity();
    u32 frame = g_engine.m_frame;
    if (animation.m_flags & TextureAnimation::Flag_FixedAngle)
    {
        if (0.0f != animation.m_angle)
            SetTextureRotation(matrix, animation.m_angle);
    }
    else
    {
        u32 frames = frame - animation.m_frame;
        if (frames && (animation.m_flags & TextureAnimation::Flag_Move) && !m_isPaused)
            animation.m_position = animation.m_position + animation.m_speed * (f32(frames) * g_engine.m_frameTime);
        if (animation.m_flags & TextureAnimation::Flag_Rotate)
        {
            if (!m_isPaused)
                animation.m_angle = f32(frames) * g_engine.m_frameTime * animation.m_rotationSpeed + animation.m_angle;
            SetTextureRotation(matrix, animation.m_angle);
        }
    }
    animation.m_frame = frame;
    Vec4 center = MakeVec4(animation.m_center.m_x, animation.m_center.m_y, 0.0f, 0.0f);
    Vec4 translation = MakeVec4(animation.m_position.m_x, animation.m_position.m_y, 0.0f, 0.0f);
    Vec4 scale = MakeVec4(animation.m_scale.m_x, animation.m_scale.m_y, 1.0f, 1.0f);
    matrix.m_rows[0].m_x *= scale.m_x;
    matrix.m_rows[0].m_y *= scale.m_x;
    matrix.m_rows[0].m_z *= scale.m_x;
    matrix.m_rows[0].m_w *= scale.m_x;
    matrix.m_rows[1].m_x *= scale.m_y;
    matrix.m_rows[1].m_y *= scale.m_y;
    matrix.m_rows[1].m_z *= scale.m_y;
    matrix.m_rows[1].m_w *= scale.m_y;
    matrix.m_rows[2].m_x = scale.m_z * matrix.m_rows[2].m_x;
    matrix.m_rows[2].m_y = scale.m_z * matrix.m_rows[2].m_y;
    matrix.m_rows[2].m_z = scale.m_z * matrix.m_rows[2].m_z;
    matrix.m_rows[2].m_w = scale.m_z * matrix.m_rows[2].m_w;
    Matrix44 before;
    SetIdentityAxes(before);
    before.m_rows[3] = -center;
    Matrix44 after;
    SetIdentityAxes(after);
    after.m_rows[3] = translation + center;
    MultiplyTransforms(matrix, after, matrix);
    MultiplyTransforms(matrix, matrix, before);
}

static inline Vec4 TransformPoint(const Vec4& x, const Matrix44& m)
{
    Vec4 result;
    result.m_x = x.m_x * m.m_rows[0].m_x + x.m_y * m.m_rows[1].m_x + x.m_z * m.m_rows[2].m_x + m.m_rows[3].m_x;
    result.m_y = x.m_x * m.m_rows[0].m_y + x.m_y * m.m_rows[1].m_y + x.m_z * m.m_rows[2].m_y + m.m_rows[3].m_y;
    result.m_z = m.m_rows[0].m_z * x.m_x + m.m_rows[1].m_z * x.m_y + x.m_z * m.m_rows[2].m_z + m.m_rows[3].m_z;
    result.m_w = m.m_rows[0].m_w * x.m_x + m.m_rows[1].m_w * x.m_y + x.m_z * m.m_rows[2].m_w + m.m_rows[3].m_w;
    return result;
}

// Copies the values one by one
struct Point4 {
    Point4(const Vec4& x) : m_x(x.m_x), m_y(x.m_y), m_z(x.m_z), m_w(x.m_w) {}

    f32 m_x, m_y, m_z, m_w;
};

void GfxAdapter::Project(Vec3& result, const Vec3& position, const Viewport& viewport, const Matrix44& matrix)
{
    Vec4 point = MakeVec4(position.m_x, position.m_y, position.m_z, 1.0f);
    Vec4 transformed = TransformPoint(point, matrix);
    Point4 x(transformed);
    f32 scale = 0.0f == x.m_w ? 0.0f : 1.0f / x.m_w;
    x.m_x *= scale;
    x.m_y *= scale;
    x.m_z *= scale;
    result.m_x = viewport.m_width * (1.0f + x.m_x) * 0.5f + viewport.m_x;
    result.m_y = viewport.m_height * (1.0f - x.m_y) * 0.5f + viewport.m_y;
    result.m_z = (viewport.m_far - viewport.m_near) * x.m_z + viewport.m_near;
}

void GfxAdapter::Unproject(Vec3& result, const Vec3& position, const Viewport& viewport, const Matrix44& matrix)
{
    Vec4 screen = MakeVec4(-1.0f + 2.0f * (position.m_x - viewport.m_x) / viewport.m_width, 1.0f - 2.0f * (position.m_y - viewport.m_y) / viewport.m_height,
        (position.m_z - viewport.m_near) / (viewport.m_far - viewport.m_near), 1.0f);
    Vec4 transformed = TransformPoint(screen, matrix);
    Point4 x(transformed);
    f32 scale = 0.0f == x.m_w ? 0.0f : 1.0f / x.m_w;
    result.m_x = scale * x.m_x;
    result.m_y = scale * x.m_y;
    result.m_z = scale * x.m_z;
}

void GfxAdapter::AddMesh(void* views, PlacedPrimitive* primitive, const ObjectReference& object, RenderWorld* world)
{
    GetGfx()->m_worlds.AddMesh(views, primitive, primitive->GetPosition().m_z, object, world);
}

void GfxAdapter::ApplyAlphaTest()
{
    bbool writesDepth = m_writesDepth != 0;
    bbool alphaTest = m_alphaTest != 0;
    SetAlphaTest(alphaTest, writesDepth, m_alphaReference, 0.0f);
}

void GfxAdapter::DisableAlphaTest()
{
    SetAlphaTest(0, 0);
}

VertexBuffer* GfxAdapter::CreateVertexBuffer(u32 count, u32 format, u32 stride, bbool isDynamic, u32 unk)
{
    return m_buffers.CreateVertexBuffer(count, format, stride, isDynamic, unk);
}

IndexBuffer* GfxAdapter::CreateIndexBuffer(u32 count, u32 unk)
{
    return m_buffers.CreateIndexBuffer(count, unk);
}

void GfxAdapter::DestroyVertexBuffer(VertexBuffer* buffer)
{
    if (buffer)
        m_buffers.DestroyVertexBuffer(buffer);
}

void GfxAdapter::DestroyLater(VertexBuffer* buffer, s32 frames)
{
    if (buffer)
        m_buffers.DestroyLater(buffer, frames);
}

void GfxAdapter::DestroyLater(IndexBuffer* buffer, s32 frames)
{
    if (buffer)
        m_buffers.DestroyLater(buffer, frames);
}

void GfxAdapter::Unk1DDF94()
{
    m_buffers.DestroyOld();
}

VertexArray::VertexArray(s32 format, u32 count)
{
    FillMemory(this, 0, sizeof(*this));
    if (format == Format_Unk7)
    {
        m_data = new (MemoryId_Graphic) MeshVertex[count];
        m_format = Format_Unk7;
    }
    else
    {
        m_data = new (MemoryId_Graphic) Vertex[count];
        m_format = 0x4005;
    }
    m_count = count;
}

VertexArray::~VertexArray()
{
    if (m_format == Format_Unk7)
    {
        delete[] static_cast<MeshVertex*>(m_data);
        m_data = NULL;
    }
    else
    {
        delete[] static_cast<Vertex*>(m_data);
        m_data = NULL;
    }
}

void* MeshWriter::Lock()
{
    void* data;
    VertexBufferManager& buffers = GetGfx()->m_buffers;
    buffers.Lock(m_mesh->GetVertexBuffer(), data);
    return data;
}

void MeshWriter::Unlock()
{
    VertexBufferManager& buffers = GetGfx()->m_buffers;
    u32 size = GetSize();
    VertexBuffer* buffer = m_mesh->GetVertexBuffer();
    buffers.Unlock(buffer, size);
}

void MeshWriter::Init(Mesh* mesh, u32 unk)
{
    m_unk10 = unk;
    m_count = 0;
    m_mesh = mesh;
    MeshPart& part = m_mesh->GetPart(0);
    part.m_first = 0;
    part.m_count = 0;
    m_unk14 = 0;
}

IndexBuffer* GfxAdapter::CreateGridIndices(u32 width, u32 height)
{
    bbool isSmall = width <= 2 && height <= 2;
    u32 count = 0x18;
    if (isSmall)
        count = 0x2000;
    IndexBuffer* buffer = m_buffers.CreateIndexBuffer(count * 6 * (width * height), 0);
    u16* start;
    buffer->Lock(start);
    u16* data = start;
    u16 vertex = 0;
    u16 rowSize = width + 1;
    for (u32 i = 0; i < count; ++i)
    {
        for (u32 y = 0; y < height; ++y)
        {
            for (u32 x = 0; x < width; ++x)
            {
                data[0] = vertex;
                data[1] = vertex + 1;
                data[2] = vertex + rowSize + 1;
                data[3] = vertex;
                data[4] = vertex + rowSize + 1;
                data[5] = vertex + rowSize;
                data += 6;
                ++vertex;
            }
            ++vertex;
        }
        vertex += rowSize;
    }
    buffer->Unlock();
    return buffer;
}

VertexBuffer* GfxAdapter::CreateGridVertices(u32 width, u32 height)
{
    struct Vertex {
        Vec3 m_position;  // z is which of the surfaces it is
        Vec2 m_texturePosition;
    };

    const u32 count = 24;
    VertexBuffer* buffer = m_buffers.CreateVertexBuffer((width + 1) * (height + 1) * count, 5, sizeof(Vertex), 0, 9);
    void* start;
    buffer->Lock(start);
    Vertex* data = static_cast<Vertex*>(start);
    f32 u, v;
    f32 stepX = 1.0f / f32(width);
    f32 stepY = 1.0f / f32(height);
    for (u32 i = 0; i < count; ++i)
    {
        v = 0.0f;
        for (u32 y = 0; y < height + 1; ++y)
        {
            u = 0.0f;
            for (u32 x = 0; x < width + 1; ++x)
            {
                data->m_position.m_x = u;
                data->m_position.m_y = v;
                data->m_position.m_z = i;
                data->m_texturePosition.m_x = u;
                data->m_texturePosition.m_y = v;
                u += stepX;
                ++data;
            }
            v += stepY;
        }
    }
    buffer->Unlock();
    return buffer;
}

void GfxAdapter::CreateGrids()
{
    for (u32 i = 0; i < c_gridCount; ++i)
    {
        m_gridIndices[i] = CreateGridIndices(s_gridSizes[i].m_width, s_gridSizes[i].m_height);
        m_gridVertices[i] = CreateGridVertices(s_gridSizes[i].m_width, s_gridSizes[i].m_height);
    }
}

void GfxAdapter::DestroyGrids()
{
    for (u32 i = 0; i < c_gridCount; ++i)
    {
        if (m_gridIndices && m_gridIndices[i])
        {
            if (m_gridIndices[i])
                m_buffers.DestroyIndexBuffer(m_gridIndices[i]);
            m_gridIndices[i] = NULL;
        }
        if (m_gridVertices && m_gridVertices[i])
        {
            if (m_gridVertices[i])
                m_buffers.DestroyVertexBuffer(m_gridVertices[i]);
            m_gridVertices[i] = NULL;
        }
    }
}

IndexBuffer* GfxAdapter::GetGridIndices(u32& width, u32& height)
{
    for (u32 i = 0; i < c_gridCount; ++i)
    {
        if (width == s_gridSizes[i].m_width && height == s_gridSizes[i].m_height)
            return m_gridIndices[i];
    }
    width = s_gridSizes[0].m_width;
    height = s_gridSizes[0].m_height;
    return m_gridIndices[0];
}

VertexBuffer* GfxAdapter::GetGridVertices(u32& width, u32& height)
{
    for (u32 i = 0; i < c_gridCount; ++i)
    {
        if (width == s_gridSizes[i].m_width && height == s_gridSizes[i].m_height)
            return m_gridVertices[i];
    }
    width = s_gridSizes[0].m_width;
    height = s_gridSizes[0].m_height;
    return m_gridVertices[0];
}

IndexBuffer* GfxAdapter::GetQuadIndices()
{
    if (!m_quadIndices)
    {
        const u32 count = 0x8000;
        IndexBuffer* buffer = m_buffers.CreateIndexBuffer(count, 0);
        m_quadIndices = buffer;
        m_quadIndexCount = count;
        u16* data;
        buffer->Lock(data);
        u32 vertex = 0;
        for (u32 i = 0; i < count / 6; ++i)
        {
            u16 first = vertex;
            data[i * 6] = first;
            data[i * 6 + 1] = vertex + 1;
            data[i * 6 + 2] = first + 2;
            data[i * 6 + 3] = first + 2;
            data[i * 6 + 4] = vertex + 3;
            data[i * 6 + 5] = first;
            vertex += 4;
        }
        buffer->Unlock();
        return m_quadIndices;
    }
    return m_quadIndices;
}

void GfxAdapter::Draw(RenderContext& context)
{
    m_passes[context.m_pass]->Begin(context, 0);
    u32 mask = context.m_mask;
    Vec3 position = View::s_current->GetCamera()->GetPosition();
    f32 depth = position.m_z;
    if (context.m_isReversed)
    {
        u32 i = context.m_last;
        u32 first = context.m_first;
        for (; i != first; --i)
        {
            context.m_current = i - 1;
            if (!context.m_list->IsEmpty())
            {
                RenderItem& item = (*context.m_list)[context.m_current];
                if (item.m_primitive->GetFlags() & mask)
                    DrawItem(context, item, depth);
            }
        }
    }
    else
    {
        u32 i = context.m_first;
        u32 last = context.m_last;
        for (; i < last; ++i)
        {
            context.m_current = i;
            if (!context.m_list->IsEmpty())
            {
                RenderItem& item = (*context.m_list)[i];
                if (item.m_primitive->GetFlags() & mask)
                    DrawItem(context, item, depth);
            }
        }
    }
    m_passes[context.m_pass]->End(context, context.m_unk40);
}

// The next one that has the light at the front, or the last
static inline u32 FindFrontLight(const RenderContext& context, u32 first, u32 last)
{
    for (u32 i = first; i < last; ++i)
    {
        const MaskResolver* next = static_cast<const MaskResolver*>((*context.m_list)[i].m_primitive);
        if (next->GetUnk4() == 1 && next->HasFrontLight())
            return i;
    }
    return last;
}

static inline u32 GetBlurMode(u32 size)
{
    u32 result = 2;
    if (!(size & 1))
        result = 1;
    return result;
}

void GfxAdapter::ResolveMasks(const RenderContext& context, const MaskResolver& resolver)
{
    if (!m_hasMasks)
        return;
    if (context.m_pass == RenderContext::Pass_Transparent || context.m_pass == RenderContext::Pass_Reflection)
    {
    if (!resolver.m_hasFrontLight && !resolver.m_hasBackLight)
        return;
    u32 current = context.m_current;
    BeginMarker("LightPass", 0);
    m_passes[context.m_pass]->Suspend(context, context.m_unk40);
    if (resolver.m_hasFrontLight)
    {
        m_frontLight.m_clears = 1;
        m_frontLight.m_clearColor = resolver.m_clearsFrontLight ? resolver.m_frontLightColor : m_frontLightColor;
        m_frontLight.m_first = current + 1;
        m_frontLight.m_last = context.m_last;
        m_frontLight.m_unk40 = 1;
        m_clearsFrontLight = 0;
        m_frontLight.m_last = FindFrontLight(m_frontLight, current + 1, m_frontLight.m_last);
        u32 size = resolver.m_blurSize;
        m_frontLightBlur = resolver.m_isFrontLightInverted ? GetBlurMode(size) : 0;
        Draw(m_frontLight);
        if (resolver.m_isFrontLightInverted)
            BlurFrontLight(size, resolver.m_blurQuality);
        if (m_target == 4 && !m_targets[m_target].IsValid())
            ResolveTarget(4);
    }
    if (resolver.m_hasBackLight)
    {
        bbool clears = resolver.m_clearsBackLight || resolver.m_isBackLightInverted;
        if (m_clearsBackLight)
        {
            m_backLight.m_clears = 1;
            const Color& color = clears ? resolver.m_backLightColor : m_backLightColor;
            m_backLight.m_clearColor = color;
        }
        else
        {
            m_backLight.m_clears = clears;
            m_backLight.m_clearColor = resolver.m_backLightColor;
        }
        m_backLight.m_last = current;
        u32 blur = m_backLightBlur;
        m_backLight.m_unk40 = 1;
        m_clearsBackLight = 0;
        u32 size = resolver.m_blurSize;
        if (!resolver.m_clearsBackLight && blur)
            Unk25C();
        m_backLightBlur = resolver.m_isBackLightInverted ? GetBlurMode(size) : 0;
        Draw(m_backLight);
        if (resolver.m_isBackLightInverted)
            BlurBackLight(size, resolver.m_blurQuality);
        m_backLight.m_first = current;
        if (m_target == 5 && !m_targets[m_target].IsValid())
            ResolveTarget(5);
    }
    m_passes[context.m_pass]->Resume(context, 0);
    EndMarker(0);
    }
}

void GfxAdapter::DrawItem(const RenderContext& context, const RenderItem& item, f32 cameraDepth)
{
    m_itemDepth = item.m_depth;
    m_depth = m_itemDepth - cameraDepth;
    m_distance = AbsSingle(m_depth);
    item.m_primitive->Draw(context, *this);
}

void GfxAdapter::SetClearColor(const Color& color, f32 depth)
{
    if (depth >= m_clearColorDepth)
    {
        m_clearColorDepth = depth;
        m_clearColor.m_b = color.m_b;
        m_clearColor.m_g = color.m_g;
        m_clearColor.m_r = color.m_r;
        m_clearColor.m_a = 0.0f;
    }
}

void GfxAdapter::SetFrontLightColor(const Color& color, f32 depth)
{
    if (depth >= m_frontLightDepth)
    {
        m_frontLightDepth = depth;
        m_frontLightColor = color;
    }
}

void GfxAdapter::SetBackLightColor(const Color& color, f32 depth)
{
    if (depth >= m_backLightDepth)
    {
        m_backLightDepth = depth;
        m_backLightColor = color;
    }
}

void GfxAdapter::SetParameters(const PrimitiveParameters* x, const RenderContext& context)
{
    m_parameters = x;
    ApplyParameters(x->m_color);
}

static inline f32 Invert(const f32& x) { return 1.0f / x; }

static inline f32 GetFogAmount(const Material& material, const f32& distance)
{
    f32 near = material.GetShaderParameters().m_floats[MaterialValues::Float_FogNear];
    f32 far = material.GetShaderParameters().m_floats[MaterialValues::Float_FogFar];
    f32 position = distance;
    s32 mode = material.GetShaderParameters().m_integers[MaterialValues::Integer_FogMode];
    position -= near;
    f32 range = far - near;
    f32 amount = 1.0f - (range - position) / range;
    switch (mode)
    {
    case MaterialValues::FogMode_Exponential:
    case MaterialValues::FogMode_ExponentialSquared:
    {
        f32 x = Invert(amount) * material.GetShaderParameters().m_floats[MaterialValues::Float_FogDensity];
        if (mode == MaterialValues::FogMode_ExponentialSquared)
            x *= x;
        amount = exp(-x);
        break;
    }
    case MaterialValues::FogMode_Constant:
        amount = material.GetShaderParameters().m_floats[MaterialValues::Float_FogDensity];
        break;
    }
    return amount;
}

void GfxAdapter::ApplyFog(const Material& material)
{
    Color color(m_fogColor);
    f32 alpha = color.m_a;
    f32 amount = GetFogAmount(material, m_distance);
    if (amount > 1.0f)
        amount = 1.0f;
    color.m_a = alpha * amount;
    ApplyParameters(color);
}

void GfxAdapter::Unk1DF270(const Material& material)
{
    Unk2CC(material);
}

void GfxAdapter::Unk1DF280(const Material& material)
{
    Unk2D4(material);
}

static inline Vec4 NormalizePlane(const Vec4& x)
{
    f32 squared = x.m_x * x.m_x + x.m_y * x.m_y + x.m_z * x.m_z;
    f32 length = sqrt(squared);
    f32 scale = 0.0f;
    if (scale != length)
        scale = 1.0f / length;
    return NewVec4(scale * x.m_x, scale * x.m_y, x.m_z * scale, x.m_w * scale);
}

static inline void SetPlane(Plane& plane, const Vec4& x)
{
    plane.m_normal.m_x = x.m_x;
    plane.m_normal.m_y = x.m_y;
    plane.m_normal.m_z = x.m_z;
    plane.m_distance = -x.m_w;
}

void GfxAdapter::UpdatePlanes(const Matrix44& matrix, Camera& camera)
{
    struct Work {
        Work(const Frustum& frustum) : m_frustum(frustum) {}

        Vec4 m_near;
        Vec4 m_bottom;
        Vec4 m_top;
        Vec4 m_right;
        Vec4 m_left;
        Matrix44 m_columns;
        Frustum m_frustum;
    };

    Work work(camera.m_frustum);
    work.m_columns.m_rows[0].m_x = matrix.m_rows[0].m_x;
    work.m_columns.m_rows[0].m_y = matrix.m_rows[1].m_x;
    work.m_columns.m_rows[0].m_z = matrix.m_rows[2].m_x;
    work.m_columns.m_rows[0].m_w = matrix.m_rows[3].m_x;
    work.m_columns.m_rows[1].m_x = matrix.m_rows[0].m_y;
    work.m_columns.m_rows[1].m_y = matrix.m_rows[1].m_y;
    work.m_columns.m_rows[1].m_z = matrix.m_rows[2].m_y;
    work.m_columns.m_rows[1].m_w = matrix.m_rows[3].m_y;
    work.m_columns.m_rows[2].m_x = matrix.m_rows[0].m_z;
    work.m_columns.m_rows[2].m_y = matrix.m_rows[1].m_z;
    work.m_columns.m_rows[2].m_z = matrix.m_rows[2].m_z;
    work.m_columns.m_rows[2].m_w = matrix.m_rows[3].m_z;
    work.m_columns.m_rows[3].m_x = matrix.m_rows[0].m_w;
    work.m_columns.m_rows[3].m_y = matrix.m_rows[1].m_w;
    work.m_columns.m_rows[3].m_z = matrix.m_rows[2].m_w;
    work.m_columns.m_rows[3].m_w = matrix.m_rows[3].m_w;
    work.m_left = -(work.m_columns.m_rows[3] + work.m_columns.m_rows[0]);
    work.m_right = work.m_columns.m_rows[0] - work.m_columns.m_rows[3];
    work.m_bottom = -(work.m_columns.m_rows[3] + work.m_columns.m_rows[1]);
    work.m_top = work.m_columns.m_rows[1] - work.m_columns.m_rows[3];
    work.m_near = -work.m_columns.m_rows[2];
    work.m_right = NormalizePlane(work.m_right);
    work.m_left = NormalizePlane(work.m_left);
    work.m_bottom = NormalizePlane(work.m_bottom);
    work.m_top = NormalizePlane(work.m_top);
    work.m_near = NormalizePlane(work.m_near);
    SetPlane(work.m_frustum.m_planes[0], work.m_left);
    SetPlane(work.m_frustum.m_planes[1], work.m_right);
    SetPlane(work.m_frustum.m_planes[2], work.m_top);
    SetPlane(work.m_frustum.m_planes[3], work.m_bottom);
    work.m_frustum.m_planes[4].m_normal.m_x = work.m_near.m_x;
    work.m_frustum.m_planes[4].m_normal.m_y = work.m_near.m_y;
    work.m_frustum.m_planes[4].m_normal.m_z = work.m_near.m_z;
    work.m_frustum.m_planes[4].m_distance = work.m_near.m_w;
    work.m_frustum.m_planes[4].m_distance = Dot(work.m_frustum.m_planes[4].m_normal, camera.GetPosition());
    camera.m_frustum = work.m_frustum;
    f32 margin = camera.m_wideMargin;
    work.m_frustum.m_planes[2].m_distance += margin;
    work.m_frustum.m_planes[3].m_distance += margin;
    work.m_frustum.m_planes[0].m_distance += margin;
    work.m_frustum.m_planes[1].m_distance += margin;
    camera.m_wideFrustum = work.m_frustum;
    f32 wideMargin = camera.m_wideMargin;
    f32 difference = camera.m_unk1DC - wideMargin;
    work.m_frustum.m_planes[2].m_distance += difference;
    work.m_frustum.m_planes[3].m_distance += difference;
    work.m_frustum.m_planes[0].m_distance += difference;
    work.m_frustum.m_planes[1].m_distance += difference;
    camera.m_unk188 = work.m_frustum;
}

}  // namespace engine
