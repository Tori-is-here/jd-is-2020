#include "ApplicationFramework.h"
#include "GfxAdapter.h"
#include "VideoManager.h"
#include "WorldManager.h"

namespace engine {

typedef bbool (*SystemEventHandler)();

void ApplicationFramework::Present()
{
    MakeCurrent(View::s_main);
    GetMainView()->Update();
    GetSystem()->Unk18();
    GetGfx()->Unk1DDF94();
}

// Draws the views of one type. Only the first one gets to be visible
bbool ApplicationFramework::DrawViews(s32 type, bbool visible)
{
    bbool result = 0;
    for (u32 i = 0; i < 2; ++i)
    {
        Vector<View*>& views = View::s_views[i];
        for (u32 j = 0; j < views.size(); ++j)
        {
            View* view = views[j];
            if (view->m_enabled && type == view->m_type)
            {
                view->m_visible = visible;
                MakeCurrent(view);
                DrawViewOnScreen();
                result = result || visible;
                visible = 0;
            }
        }
    }
    return result;
}

void ApplicationFramework::Draw(f32 time)
{
    GetGfx()->m_fogBoxes.Unk25071C();
    GetGfx()->BeginFrame();
    GetUnk30C()->Unk1F9478(1);
    if (!GetConfig()->m_unkCC)
    {
        GetVideos()->Draw();
        if (g_engine.m_camera)
            g_engine.m_camera->Unk18();
        GetUnkD870()->Draw();
        GetWorldManager()->Draw();
    }
    DrawViews(0, 1);
    bbool drawn = DrawViews(2, 1);
    DrawViews(3, !drawn);
    GetGfx()->EndFrame();
}

static inline View* GetFirstView()
{
    return View::s_views[0][0];
}

static inline bbool IsRemoteView(View* view)
{
    return view == View::s_remote;
}

void ApplicationFramework::DrawView(View* view)
{
    view->Unk2E3038();
    if (GetGfx()->IsDeviceLost())
        return;

    if (!GetGfx()->Unk1DC2C8(view))
    {
        GetUnk30C()->Unk1F9330(view);
        GetUnk30C()->Unk1F93D8(view);
        GetGfx()->Unk1DC36C(view);
        GetGfx()->Unk134(view);
        GetGfx()->Unk1DC3BC(view);
        GetGfx()->Unk1DC8EC(view);
        GetGfx()->Unk1DD080(view);
        if (!GetConfig()->m_unkCC)
        {
            if (!IsRemoteView(view) && view->Unk2E3038())
                GetFirstView();
            if (!GetGfx()->GetUnk464())
                GetGfx()->Unk1DBD3C(view);
        }
        GetGfx()->Unk138(view);
    }
    else
        GetGfx()->ClearView(view);
}

void ApplicationFramework::DrawViewOnScreen()
{
    View::s_current->Unk2E3038();
    View::s_current->Update();
    GetGfx()->BeginView();
    DrawView(View::s_current);
    View::s_current->Unk2E3038();
    GetGfx()->EndView();
}

void ApplicationFramework::MakeCurrent(View* view)
{
    view->MakeCurrent();
}

static bbool OnUnk0() { return 1; }

static bbool OnUnk3()
{
    GetUnkD870()->Unk651A2C();
    return 1;
}

static SystemEventHandler s_systemEventHandlers[] = {OnUnk0, OnUnk0, OnUnk0, OnUnk3, OnUnk0, NULL};

bbool OnSystemEvent(u32 event)
{
    SystemEventHandler handler = s_systemEventHandlers[event];
    if (handler == NULL)
        return 0;
    else
        return handler();
}

}  // namespace engine
