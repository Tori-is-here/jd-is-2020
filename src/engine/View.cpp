#include "Engine.h"
#include "GfxAdapter.h"

namespace engine {

void View::Init()
{
    DeleteCamera();
    m_camera = new (MemoryId_Default) Camera;
    m_type = 0;
}

void View::DeleteCamera()
{
    if (m_camera)
    {
        delete m_camera;
        m_camera = NULL;
    }
}

void View::SetFrustum(const Frustum& x)
{
    m_frustum = x;
    m_type = 1;
}

void View::SetMain()
{
    s_main = this;
    SetEnabled(1);
}

bbool View::Unk2E3038() { return this == s_main; }

void View::SetRemote()
{
    s_remote = this;
    SetEnabled(1);
}

void View::MakeCurrent()
{
    s_current = this;
    SetEnabled(1);
}

void View::Remove(View* x)
{
    for (u32 i = 0; i < 2; ++i)
    {
        s32 index = s_views[i].FindIndex(x);
        if (index >= 0)
        {
            s_views[i].SwapRemove(index);
            if (x == s_main)
                s_main = s_views[i].size() ? s_views[0][0] : NULL;
        }
    }
}

void View::Destroy(View* x)
{
    delete x;
    Remove(x);
}

View* View::Create(const char* name, u32 mask, u32 list, bbool main)
{
    View* view = new (MemoryId_Thread) View(mask, list);
    view->m_name.Set(String8(name));
    s_views[list].push_back(view);
    if (main && !s_main)
        s_main = view;
    return view;
}

void View::DeleteAll()
{
    for (u32 i = 0; i < 2; ++i)
    {
        for (;;)
        {
            if (!s_views[i].size())
                break;
            Destroy(s_views[i][0]);
        }
    }
}

View::View(u32 mask, u32 list)
    : m_unk8(0), m_unk14(Vec2::c_zero), m_unk1C(Vec2::c_zero), m_mask(mask), m_list(list)
{
    m_camera = NULL;
    m_unk8 = 0;
    m_enabled = 0;
    m_type = 4;
    m_unk10 = 0;
    m_world = -1;
    m_capture = 0;
    m_visible = 0;
    SetScreenArea(0.0f, 0.0f, 1.0f, 1.0f);
}

View::~View() { DeleteCamera(); }

void View::SetSize(u32 width, u32 height)
{
    m_viewport.m_width = width;
    m_viewport.m_height = height;
}

void View::SetViewport(f32 near, f32 far, u32 left, u32 top, u32 right, u32 bottom)
{
    m_viewport.m_x = left;
    m_viewport.m_y = top;
    m_viewport.m_width = right - left;
    m_viewport.m_height = bottom - top;
    m_viewport.m_near = near;
    m_viewport.m_far = far;
}

void View::SetScreenArea(f32 left, f32 top, f32 right, f32 bottom)
{
    m_left = left;
    m_top = top;
    m_right = right;
    m_bottom = bottom;
    m_unkB4 = 1.0f;
    m_unkB8 = 1.0f;
}

void View::Unproject(const Vec3& position, Vec3& result)
{
    Matrix44 view, projection, matrix, inverse;
    f32 z = m_camera->m_position.m_z, y = m_camera->m_position.m_y, x = m_camera->m_position.m_x;
    Vec3 from(x, y, z);
    Vec3 target = from + m_camera->m_direction;
    f32 upZ = m_camera->m_up.m_z, upY = m_camera->m_up.m_y, upX = m_camera->m_up.m_x;
    Vec3 up(upX, upY, upZ);
    GfxAdapter::MakeLookAt(view, from, target, up);
    GfxAdapter::MakePerspective(projection, m_camera->GetFieldOfView(), m_camera->GetAspectRatio(), m_camera->GetNear(), m_camera->GetFar());
    if (m_camera->m_mirror & Camera::Mirror_X)
    {
        Vec4 scale = MakeVec4(-1.0f, 1.0f, 1.0f, 1.0f);
        Vec4 translation = view.m_rows[3];
        Vec4 axis = view.m_rows[0];
        translation = translation * scale;
        axis = -axis;
        view.m_rows[0] = axis;
        view.m_rows[3] = translation;
    }
    if (m_camera->m_mirror & Camera::Mirror_Y)
    {
        Vec4 scale = MakeVec4(1.0f, -1.0f, 1.0f, 1.0f);
        Vec4 translation = view.m_rows[3];
        Vec4 axis = view.m_rows[1];
        translation = translation * scale;
        axis = -axis;
        view.m_rows[1] = axis;
        view.m_rows[3] = translation;
    }
    Multiply(matrix, view, projection);
    Invert(inverse, matrix);
    GetGfx()->Unproject(result, position, m_viewport, inverse);
}

void View::Project(const Vec3& position, Vec3& result)
{
    Matrix44 view, projection, matrix;
    f32 z = m_camera->m_position.m_z, y = m_camera->m_position.m_y, x = m_camera->m_position.m_x;
    Vec3 from(x, y, z);
    Vec3 target = from + m_camera->m_direction;
    f32 upZ = m_camera->m_up.m_z, upY = m_camera->m_up.m_y, upX = m_camera->m_up.m_x;
    Vec3 up(upX, upY, upZ);
    GfxAdapter::MakeLookAt(view, from, target, up);
    GfxAdapter::MakePerspective(projection, m_camera->GetFieldOfView(), m_camera->GetAspectRatio(), m_camera->GetNear(), m_camera->GetFar());
    Multiply(matrix, view, projection);
    GetGfx()->Project(result, position, m_viewport, matrix);
}

void View::Update()
{
    GetGfx()->SetScreenSize(GetGfx()->GetWidth() * m_right, GetGfx()->GetHeight() * m_bottom);
    GetGfx()->SetScreenPosition(GetGfx()->GetWidth() * m_left, GetGfx()->GetHeight() * m_top);
    m_camera->Apply();
}

void View::SetEnabled(bbool x) { m_enabled = x; }

View* View::s_main;
View* View::s_remote;
View* View::s_current;
Vector<View*> View::s_views[2];

}  // namespace engine
