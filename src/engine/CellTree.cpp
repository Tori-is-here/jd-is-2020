#include "CellTree.h"
#include "Scene.h"
#include "SubSceneActor.h"
#include "World.h"

namespace engine {

CellTree::CellTree() : m_isUpdating(0), m_isDrawn(1)
{
    for (s32 i = 0; i < 2; ++i)
        m_groups.push_new();
    Chunk chunk;
    MakeChunk(chunk, m_chunks.size());
    m_chunks.push_back(chunk);
    m_layers.m_count = c_layerCount;
    SetEnabled(1);
    for (u32 i = 0; i < 3; ++i)
        m_unk10[i].m_count = c_layerCount;
    m_mutex.Init();
}

CellTree::~CellTree()
{
    {
        ScopedLock lock(m_mutex);
        u32 count = m_chunks.size();
        for (u32 i = 0; i < count; ++i)
            delete[] m_chunks[i].m_cells;
    }
    m_mutex.Shutdown();
}

void CellTree::Add(Pickable* object)
{
    Cell* cell;
    {
        ScopedLock lock(m_mutex);
        cell = TakeCell();
    }
    cell->m_object = object;
    cell->m_group = 1;
    cell->m_layer = 0;
    cell->m_hasScene = DynamicCast<SubSceneActor>(object, SubSceneActor::c_id) != NULL;
    cell->m_checkedFrame = 0;
    cell->m_updatedFrame = 0;
    cell->m_unkC_3 = 0;
    cell->m_unkC_4 = 0;
    cell->m_parent = NULL;
    cell->m_isFree = 0;
    cell->m_shownBy.clear();
    cell->m_views = Cell::c_allViews;
    cell->m_unk8 = 0;
    if (object->GetWorld())
        cell->m_unkC_0 = object->GetWorld()->IsUnk2C_3();
    else
        cell->m_unkC_0 = 0;
    object->SetCell(cell);
}

inline void CellTree::FreeCell(Cell* cell)
{
    ScopedLock lock(m_mutex);
    Chunk& chunk = m_chunks[cell->m_chunk];
    if (chunk.m_lastFree)
    {
        chunk.m_lastFree->m_nextFree = cell;
        cell->m_previousFree = chunk.m_lastFree;
    }
    else
    {
        chunk.m_firstFree = cell;
        cell->m_previousFree = NULL;
    }
    chunk.m_lastFree = cell;
    cell->m_nextFree = NULL;
}

void CellTree::Remove(Pickable* object)
{
    Cell* cell = object->GetCell();
    cell->m_object = NULL;
    cell->m_group = 2;
    cell->m_oldState = Cell::State_None;
    cell->m_views = Cell::c_allViews;
    cell->m_unk8 = 0;
    cell->m_isFree = 1;
    FreeCell(cell);
    object->SetCell(NULL);
}

void CellTree::Activate(Pickable* object, bbool unk)
{
    Cell* cell = object->GetCell();
    cell->m_unkC_3 = unk;
    s32 i = m_deactivated.FindIndex(object);
    if (i != -1)
    {
        m_deactivated.SwapRemove(i);
        if (!object->GetUnk8_6() && cell->GetState() && cell->GetOldState() == cell->GetState())
        {
            object->Unk318550();
            if (!object->IsUnk8_8() && cell->GetState() == Cell::State_Active)
                object->Unk60();
        }
        if (cell->IsUnkC_2())
            return;
    }
    if (!unk)
    {
        cell->m_previousFree = NULL;
        cell->m_nextFree = NULL;
    }
    m_alwaysActive.push_back(cell);
    cell->m_isAlwaysActive = 1;
    cell->m_checkedFrame = 0;
    cell->m_updatedFrame = 0;
}

void CellTree::Deactivate(Pickable* object)
{
    Cell* cell = object->GetCell();
    if (m_isUpdating)
    {
        if (m_deactivated.FindIndex(object) == -1)
            m_deactivated.push_back(object);
    }
    else
        Deactivate(cell, object);
}

void CellTree::Deactivate(Cell* cell, Pickable* object)
{
    Remove(cell->m_layer, cell);
    if (object->IsUnk8_8())
        object->Unk64();
    if (object->GetUnk8_6())
        object->Unk3185A8();
    s32 i = m_alwaysActive.FindIndex(cell);
    if (i != -1)
        m_alwaysActive.RemoveAt(i);
    cell->m_isAlwaysActive = 0;
    cell->m_previousFree = NULL;
    cell->m_oldState = Cell::State_None;
    cell->m_state = Cell::State_None;
    cell->m_nextFree = NULL;
}

void CellTree::Update(f32 time)
{
    m_isUpdating = 1;
    m_visible.clear();
    m_subScenes.clear();
    for (u32 i = 0; i < c_layerCount; ++i)
        m_layers.m_layers[i].Clear();
    CheckAlwaysActive();
    CheckViews();
    UpdateStates(0);
    for (u32 i = 0; i < c_layerCount; ++i)
    {
        f32 layerTime = m_layers.m_layers[i].IsEnabled() ? time : 0.0f;
        for (u32 j = 0; j < 2; ++j)
        {
            Cell* first = m_layers.m_layers[i].GetFirst(j);
            if (first)
                UpdateObjects(layerTime, i, first);
        }
    }
    UpdateSceneBounds();
    m_isUpdating = 0;
    for (u32 i = 0; i < c_layerCount; ++i)
        m_layers.m_layers[i].Clear();
}

void CellTree::CheckViews()
{
    for (s32 i = 0; i < 2; ++i)
    {
        Vector<View*>& views = GetViews(i);
        for (u32 j = 0; j < views.size(); ++j)
        {
            View* view = views[j];
            if (view->m_enabled)
            {
                AddFunction function;
                function.m_tree = this;
                CheckView(view, m_cells.begin(), m_cells.end(), function);
            }
        }
    }
}

inline void CellTree::AddFunction::operator()(Cell* cell) const
{
    CellTree* tree = m_tree;
    cell->m_checkedFrame = g_engine.m_frame;
    tree->AddToLayer(cell);
}

template <class I, class F>
void CellTree::CheckView(View* view, I first, I last, F function)
{
    u32 mask = view->m_mask;
    u32 id = view->m_unk88;
    if (view->m_camera)
    {
        I i = first;
        I end = last;
        if (i != end)
        {
        for (; i != end; ++i)
        {
            Cell* cell = *i;
            if ((mask & cell->m_views) && id == cell->m_unk8)
            {
                if (cell->m_checkedFrame == g_engine.m_frame)
                {
                    if (cell->m_state != Cell::State_Active)
                    {
                        cell->m_state = Cell::State_Active;
                        cell->m_shownBy.push_back(view);
                    }
                    else
                        cell->m_shownBy.push_back(view);
                }
                else
                {
                    cell->m_shownBy.clear();
                    function(cell);
                    cell->m_state = Cell::State_Active;
                    cell->m_shownBy.push_back(view);
                }
            }
        }
        }
    }
    else
    {
        I i = first;
        I end = last;
        if (i != end)
        {
        for (; i != end; ++i)
        {
            Cell* cell = *i;
            if (cell->m_checkedFrame != g_engine.m_frame)
            {
                cell->m_state = Cell::State_Loading;
                cell->m_shownBy.clear();
                function(cell);
            }
        }
        }
    }
}

void CellTree::CheckAlwaysActive()
{
    u32 count = m_alwaysActive.size();
    for (u32 i = 0; i < count; ++i)
    {
        Cell* cell = m_alwaysActive[i];
        cell->m_state = Cell::State_Active;
        cell->m_shownBy.clear();
        cell->m_checkedFrame = g_engine.m_frame;
        for (s32 j = 0; j < 2; ++j)
        {
            Vector<View*>& views = GetViews(j);
            for (u32 k = 0; k < views.size(); ++k)
            {
                View* view = views[k];
                if (view->m_enabled && view->m_camera && (cell->m_views & view->m_mask) && cell->m_unk8 == view->m_unk88)
                    cell->m_shownBy.push_back(view);
            }
        }
        AddToLayer(cell);
    }
}

void CellTree::UpdateStates(u32 unk)
{
    for (u32 i = 0; i < c_layerCount; ++i)
    {
        Vector<Cell*>& cells = m_layers[i].GetCells();
        u32 count = cells.size();
        for (u32 j = 0; j < count; ++j)
        {
            Cell* cell = cells[j];
            if (cell->m_state != Cell::State_Loading)
            {
                bbool canUpdate = IsReady(cell);
                u32 state = Cell::State_Loading;
                if (canUpdate)
                    state = Cell::State_Active;
                cell->m_state = state;
            }
            cell->m_updatedFrame = g_engine.m_frame;
            SubSceneActor* actor = cell->HasScene() ? static_cast<SubSceneActor*>(cell->m_object) : NULL;
            Remove(i, cell);
            Insert(i, cell);
            if (actor && actor->IsSinglePiece())
            {
                // All of its objects appear at the same time
                bbool isReady = 1;
                bbool isActive = 0;
                bbool isEnabled = cell->m_object->IsEnabled();
                if (cell->m_oldState == Cell::State_Active && cell->m_state == Cell::State_Active)
                    isActive = 1;
                m_subScenes.push_back(actor);
                for (u32 k = 0; k < m_subScenes.size(); ++k)
                {
                    SubSceneActor* other = m_subScenes[k];
                    Scene* scene = other->GetSubScene();
                    if (scene)
                    {
                        for (u32 l = 0; l < scene->GetObjects().size(); ++l)
                        {
                            Pickable* object = scene->GetObjects()[l];
                            if (!object->IsRemoving())
                            {
                                Cell* child = object->GetCell();
                                child->m_shownBy.clear();
                                Cell* parent = other->GetCell();
                                for (u32 m = 0; m < parent->m_shownBy.size(); ++m)
                                {
                                    View* view = parent->m_shownBy[m];
                                    if (view->m_camera && (child->m_views & view->m_mask) && child->m_unk8 == view->m_unk88)
                                        child->m_shownBy.push_back(view);
                                }
                                if (isReady && !object->IsLoaded())
                                {
                                    if (child->m_oldState == Cell::State_None && child->m_checkedFrame == 0 && child->m_updatedFrame == 0 && isEnabled
                                        && isActive)
                                    {
                                        child->m_oldState = child->m_state = Cell::State_Loading;
                                        Load(object);
                                        object->Unk318610();
                                        if (!object->IsLoaded())
                                            isReady = 0;
                                    }
                                    else
                                        isReady = 0;
                                }
                            }
                        }
                        u32 l = 0;
                        u32 sceneCount = scene->GetSubScenes().size();
                        if (sceneCount)
                        {
                            for (; l < sceneCount; ++l)
                            {
                                SubSceneActor* child = scene->GetSubScenes()[l];
                                m_subScenes.push_back(child);
                            }
                        }
                    }
                }
                u32 objectCount = m_unk308.size();
                for (u32 k = 0; k < objectCount; ++k)
                {
                    Pickable* object = m_unk308[k];
                    Cell* child = object->GetCell();
                    bbool isShown = isReady && object->IsEnabled();
                    bbool isUpdated = isEnabled && isShown;
                    child->m_state = isUpdated ? cell->m_state : Cell::State_Loading;
                    child->m_updatedFrame = g_engine.m_frame;
                    Remove(i, child);
                    Insert(i, child);
                }
                m_subScenes.clear();
                m_unk308.clear();
            }
        }
    }
}

void CellTree::Draw()
{
    if (m_isDrawn)
    {
        u32 count = m_visible.size();
        for (u32 i = 0; i < count; ++i)
        {
            Pickable* object = m_visible[i];
            Cell* cell = object->GetCell();
            if (cell->m_shownBy.size())
                object->Draw(&cell->m_shownBy);
        }
        GetUnk30C()->Unk1F9048();
    }
}

void CellTree::EndFrame() { RemoveDeactivated(); }

void CellTree::Insert(u32 layer, Cell* cell) { m_layers.m_layers[layer].Insert(cell); }

void CellTree::Remove(u32 layer, Cell* cell) { m_layers.m_layers[layer].Remove(cell); }

void CellTree::AddToLayer(Cell* cell) { m_layers.m_layers[cell->m_layer].Add(cell); }

void CellTree::UpdateObjects(f32 time, u32 layer, Cell* cell)
{
    Layer& cells = m_layers.m_layers[layer];
    Cell* next;
    for (; cell; cell = next)
    {
        f32 objectTime = time;
        Pickable* object = cell->m_object;
        next = cell->m_next;
        if (cell->GetState() != cell->GetOldState())
        {
            switch (cell->GetState())
            {
            case Cell::State_Loading:
                Load(object);
                break;
            case Cell::State_Active:
                Unk345BE4(object);
                if (0.0f == time)
                    objectTime = g_engine.m_frameTime;
                break;
            }
        }
        else if (cell->m_updatedFrame != g_engine.m_frame)
        {
            cells.Remove(cell);
            cell->m_oldState = Cell::State_None;
            Pickable* removed = cell->m_object;
            if (removed->IsUnk8_8())
                removed->Unk64();
            if (removed->GetUnk8_6())
                removed->Unk3185A8();
            continue;
        }
        cell->m_oldState = cell->m_state;
        switch (cell->GetState())
        {
        case Cell::State_Loading:
            Unk345BF8(object);
            break;
        case Cell::State_Active:
            UpdateObject(objectTime, object, cell);
            break;
        }
    }
}

void CellTree::Load(Pickable* object)
{
    if (object->IsUnk8_8())
        object->Unk64();
    if (!object->GetUnk8_6())
        object->Unk318550();
}

void CellTree::Unk345BE4(Pickable* object) { object->Unk60(); }

void CellTree::Unk345BF8(Pickable* object) { object->Unk318610(); }

void CellTree::UpdateObject(f32 time, Pickable* object, Cell* cell)
{
    if (object->IsEnabled())
    {
        bbool isLoaded = object->IsLoaded();
        if (!isLoaded)
            isLoaded = object->Unk318610();
        if (isLoaded)
        {
            object->Update(time);
            AddToSceneBounds(object);
        }
        if (cell->m_shownBy.size())
            m_visible.push_back(object);
    }
}

void CellTree::RemoveDeactivated()
{
    u32 count = m_deactivated.size();
    for (u32 i = 0; i < count; ++i)
    {
        Pickable* object = m_deactivated[i];
        Cell* cell = object->GetCell();
        Deactivate(cell, object);
        if (cell->m_updatedFrame == g_engine.m_frame)
        {
            s32 index = m_visible.FindIndex(object);
            if (index != -1)
                m_visible.SwapRemove(index);
        }
    }
    m_deactivated.clear();
}

void CellTree::Attach(Cell* parent, Cell* child)
{
    if (s32(child->m_layer) == s32(parent->m_layer) && child->m_parent != parent)
    {
        if (child->m_parent)
            Detach(child);
        child->m_parent = parent;
        parent->m_children.push_back(child);
    }
}

void CellTree::Detach(Cell* parent, Cell* child)
{
    if (child->m_parent == parent)
    {
        child->m_parent = NULL;
        s32 i = parent->m_children.FindIndex(child);
        if (i != -1)
            parent->m_children.SwapRemove(i);
    }
}

void CellTree::Detach(Cell* child)
{
    Cell* parent = child->m_parent;
    if (parent)
    {
        child->m_parent = NULL;
        s32 i = parent->m_children.FindIndex(child);
        if (i != -1)
            parent->m_children.SwapRemove(i);
    }
}

void CellTree::DetachChildren(Cell* parent)
{
    Vector<Cell*> children = parent->m_children;
    for (u32 i = 0; i < children.size(); ++i)
        Detach(parent, children[i]);
}

void CellTree::MakeChunk(Chunk& chunk, u32 index)
{
    Cell* cells = new (MemoryId_Scene) Cell[c_chunkSize];
    chunk.m_cells = cells;
    chunk.m_firstFree = cells;
    chunk.m_lastFree = &cells[c_chunkSize - 1];
    chunk.m_index = index;
    Cell* previous = NULL;
    for (u32 i = 0; i < c_chunkSize; ++i)
    {
        Cell* cell = &chunk.m_cells[i];
        cell->m_object = NULL;
        cell->m_group = 2;
        cell->m_chunk = index;
        cell->m_previous = NULL;
        cell->m_next = NULL;
        cell->m_previousFree = previous;
        cell->m_oldState = Cell::State_None;
        cell->m_state = Cell::State_None;
        cell->m_parent = NULL;
        cell->m_unkC_0 = 1;
        cell->m_hasScene = 0;
        cell->m_isAlwaysActive = 0;
        cell->m_isFree = 1;
        cell->m_unkC_3 = 0;
        cell->m_unkC_4 = 0;
        cell->m_checkedFrame = 0;
        cell->m_updatedFrame = 0;
        cell->m_layer = 0;
        cell->m_views = 0;
        cell->m_unk8 = 0;
        if (cell->m_previousFree)
            cell->m_previousFree->m_nextFree = cell;
        previous = cell;
    }
    previous->m_nextFree = NULL;
}

Cell* CellTree::TakeCell()
{
    u32 count = m_chunks.size();
    for (u32 i = 0; i < count; ++i)
    {
        Chunk& chunk = m_chunks[i];
        Cell* cell = chunk.m_firstFree;
        if (cell)
        {
            chunk.m_firstFree = cell->m_nextFree;
            if (chunk.m_firstFree)
                chunk.m_firstFree->m_previousFree = NULL;
            if (chunk.m_lastFree == cell)
                chunk.m_lastFree = chunk.m_firstFree;
            cell->m_nextFree = NULL;
            return cell;
        }
    }
    Chunk chunk;
    MakeChunk(chunk, count);
    Cell* cell = chunk.m_firstFree;
    chunk.m_firstFree = cell->m_nextFree;
    if (chunk.m_firstFree)
        chunk.m_firstFree->m_previousFree = NULL;
    m_chunks.push_back(chunk);
    cell->m_nextFree = NULL;
    return cell;
}

bbool CellTree::IsReady(Cell* cell)
{
    if (cell->m_state == Cell::State_Loading || !cell->m_unkC_0 || (cell->m_unkC_4 && !cell->m_shownBy.size()))
        return 0;
    Pickable* object = cell->m_object;
    if (!object->IsEnabled())
        return 0;
    if (object->IsLoaded())
        return 1;
    if (!object->GetUnk8_6())
    {
        object->Unk318550();
        object->Unk318610();
        return object->IsLoaded();
    }
    return 0;
}

void CellTree::UpdateSceneBounds()
{
    for (s32 i = m_subScenes.size() - 1; i >= 0; --i)
    {
        SubSceneActor* actor = m_subScenes[i];
        Aabb bounds(actor->GetPosition2());
        Scene* scene = actor->GetSubScene();
        if (scene)
        {
            for (u32 j = 0; j < scene->GetObjects().size(); ++j)
                bounds.Add(scene->GetObjects()[j]->GetFlatBounds());
        }
        actor->SetBounds(bounds);
    }
    m_subScenes.clear();
}

void CellTree::AddToSceneBounds(Pickable* object)
{
    Cell* cell = object->GetCell();
    if (cell && (!cell->IsUnkC_2() || cell->m_unkC_3))
    {
        Scene* scene = cell->m_object->GetScene();
        if (scene)
        {
            SubSceneActor* holder = scene->GetHolder();
            if (holder)
                holder->AddToBounds(object->GetFlatBounds());
        }
    }
}

Vector<View*>& CellTree::GetViews(u32 i) { return View::GetViews(i); }

void CellTree::SetEnabled(bbool x)
{
    for (u32 i = 0; i < c_layerCount; ++i)
        m_layers.m_layers[i].SetEnabled(x);
}

void CellTree::SetEnabled(u32 last, bbool x)
{
    for (u32 i = 0; i <= last; ++i)
        m_layers.m_layers[i].SetEnabled(x);
}

CellTree::Layer::Layer() : m_enabled(0)
{
    for (u32 i = 0; i < c_groupCount; ++i)
    {
        m_first[i] = NULL;
        m_last[i] = NULL;
    }
}

void CellTree::Layer::Clear() { m_cells.clear(); }

void CellTree::Layer::SetEnabled(bbool x) { m_enabled = x; }

Vector<Cell*>& CellTree::Layer::GetCells() { return m_cells; }

bbool CellTree::Layer::IsEnabled() const { return m_enabled; }

void CellTree::Layer::Insert(Cell* cell)
{
    s32 group = cell->m_group;
    Cell* parent = cell->m_parent;
    Cell*& last = m_last[group];
    Cell*& first = m_first[group];
    if (parent && group == s32(parent->m_group) && parent->m_updatedFrame == cell->m_updatedFrame)
    {
        if (parent->GetLayer() == cell->GetLayer())
            InsertAfter(parent, cell);
    }
    else
    {
        if (last)
        {
            last->m_next = cell;
            cell->m_previous = last;
        }
        else
            first = cell;
        last = cell;
    }
    // The children have to come after it
    for (u32 i = 0; i < cell->m_children.size(); ++i)
    {
        Cell* child = cell->m_children[i];
        if (group == s32(child->m_group) && child->m_updatedFrame == cell->m_updatedFrame && child->GetLayer() == cell->GetLayer())
        {
            Remove(child);
            Insert(child);
        }
    }
}

void CellTree::Layer::InsertAfter(Cell* previous, Cell* cell)
{
    if (previous->m_next)
    {
        cell->m_next = previous->m_next;
        previous->m_next->m_previous = cell;
        previous->m_next = cell;
        cell->m_previous = previous;
    }
    else
    {
        previous->m_next = cell;
        cell->m_previous = previous;
    }
    u32 group = cell->m_group;
    if (previous == m_last[group])
        m_last[group] = cell;
}

void CellTree::Layer::Remove(Cell* cell)
{
    u32 group = cell->m_group;
    Cell*& first = m_first[group];
    Cell*& last = m_last[group];
    if (first == cell)
        first = cell->m_next;
    else if (cell->m_previous)
        cell->m_previous->m_next = cell->m_next;
    if (last == cell)
        last = cell->m_previous;
    else if (cell->m_next)
        cell->m_next->m_previous = cell->m_previous;
    cell->m_previous = NULL;
    cell->m_next = NULL;
}

Cell* CellTree::Layer::GetFirst(u32 group) const { return m_first[group]; }

void CellTree::Layer::Add(Cell* cell) { m_cells.push_back(cell); }

}  // namespace engine
