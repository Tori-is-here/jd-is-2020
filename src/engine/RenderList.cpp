#include "Engine.h"
#include "GfxAdapter.h"
#include "QuickSort.h"

namespace engine {

// The code of the game shows that these optimizations were off in this file
#pragma opt_common_subs off
#pragma opt_loop_invariants off
#pragma opt_unroll_loops off

struct IsItemBelow {
    static bbool Compare(const RenderItem& a, const RenderItem& b)
    {
        s32 orderB = b.m_order;
        s32 orderA = a.m_order;
        if (orderA == orderB)
        {
            f32 depthA = a.m_depth;
            f32 depthB = b.m_depth;
            if (depthA == depthB)
                return b.m_primitive > a.m_primitive;
            return depthA < depthB;
        }
        return orderA < orderB;
    }
    bbool operator()(const RenderItem& a, const RenderItem& b) const
    {
        return Compare(a, b);
    }
};

// The same, but primitives at the same place are in the opposite order
struct IsItemBelowReversed {
    static bbool Compare(const RenderItem& a, const RenderItem& b)
    {
        s32 orderB = b.m_order;
        s32 orderA = a.m_order;
        if (orderA == orderB)
        {
            f32 depthA = a.m_depth;
            f32 depthB = b.m_depth;
            if (depthA == depthB)
                return b.m_primitive < a.m_primitive;
            return depthA < depthB;
        }
        return orderA < orderB;
    }
    bbool operator()(const RenderItem& a, const RenderItem& b) const
    {
        return Compare(a, b);
    }
};

// Makes primitives at the same place flicker, so that they are easy to find
static bbool s_showsConflicts;

void RenderList::Sort()
{
    if (s_showsConflicts && ((g_engine.m_frame >> 1) & 1))
        QuickSortRange(m_items.begin(), m_items.end(), IsItemBelow());
    else
        QuickSortRange(m_items.begin(), m_items.end(), IsItemBelowReversed());
}

void RenderList::Clear()
{
    m_items.RemoveAll();
    m_flags = 0;
}

RenderList::RenderList()
{
    m_items.Reserve(0x400);
    m_flags = 0;
}

bbool RenderWorld::IsEmpty() const
{
    bbool isEmpty = m_transparent.IsEmpty() && m_opaque.IsEmpty();
    isEmpty = isEmpty && m_unk20.IsEmpty();
    isEmpty = isEmpty && m_postProcesses.IsEmpty();
    for (u32 i = 0; i < c_layerCount && isEmpty; ++i)
        isEmpty = isEmpty && m_layers[i].IsEmpty();
    return isEmpty;
}

void WorldList::AddToLayer(View* view, Primitive* primitive, f32 depth, const ObjectReference& object, u32 order)
{
    if (view->m_world != c_noWorld)
    {
        RenderList& list = m_worlds[view->m_world]->GetLayer(0);
        list.Add(primitive, depth, order);
        list.AddFlags(primitive->GetFlags());
    }
}

void WorldList::AddMesh(void* views, Primitive* primitive, f32 depth, const ObjectReference& object, RenderWorld* world)
{
    Vector<View*>& list = *static_cast<Vector<View*>*>(views);
    Vector<View*>::Iterator i = list.begin();
    Vector<View*>::Iterator end = list.end();
    if (i != end)
    {
        for (; i != end; ++i)
            AddMesh(*i, primitive, depth, object, world);
    }
}

void WorldList::AddMesh(View* view, Primitive* primitive, f32 depth, const ObjectReference& object, RenderWorld* world)
{
    if (view->m_world != c_noWorld)
    {
        RenderList& list = m_worlds[view->m_world]->GetTransparent();
        list.Add(primitive, depth, reinterpret_cast<u32>(world));
        list.AddFlags(primitive->GetFlags());
    }
}

void WorldList::Unk2AFC4C(void* views, Primitive* primitive, f32 depth, const ObjectReference& object, RenderWorld* world)
{
    Vector<View*>& list = *static_cast<Vector<View*>*>(views);
    Vector<View*>::Iterator i = list.begin();
    Vector<View*>::Iterator end = list.end();
    if (i != end)
    {
        for (; i != end; ++i)
            Unk2AFC4C(*i, primitive, depth, object, world);
    }
}

void WorldList::Unk2AFC4C(View* view, Primitive* primitive, f32 depth, const ObjectReference& object, RenderWorld* world)
{
    if (view->m_world != c_noWorld)
    {
        RenderList& list = m_worlds[view->m_world]->m_unk20;
        list.Add(primitive, depth, reinterpret_cast<u32>(world));
        list.AddFlags(primitive->GetFlags());
    }
}

void WorldList::AddPostProcess(void* views, PostProcessParameters* parameters, f32 depth, const ObjectReference& object, RenderWorld* world)
{
    Vector<View*>& list = *static_cast<Vector<View*>*>(views);
    Vector<View*>::Iterator i = list.begin();
    Vector<View*>::Iterator end = list.end();
    if (i != end)
    {
        for (; i != end; ++i)
            AddPostProcess(*i, parameters, depth, object, world);
    }
}

void WorldList::AddPostProcess(View* view, PostProcessParameters* parameters, f32 depth, const ObjectReference& object, RenderWorld* world)
{
    if (view->m_world != c_noWorld)
        m_worlds[view->m_world]->GetPostProcesses().Add(reinterpret_cast<Primitive*>(parameters), depth, reinterpret_cast<u32>(world));
}

u32 WorldList::GetActive()
{
    RenderWorld* world = new (MemoryId_AfterFx) RenderWorld;
    m_worlds.push_back(world);
    return m_worlds.size() - 1;
}

void WorldList::Shutdown()
{
    u32 count = m_worlds.size();
    for (u32 i = 0; i < count; ++i)
        delete m_worlds[i];
    m_worlds.clear();
}

void WorldList::Clear(u32 i)
{
    if (i != c_noWorld)
        m_worlds[i]->Clear();
}

}  // namespace engine
