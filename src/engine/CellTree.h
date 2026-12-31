#ifndef ENGINE_CELL_TREE_H
#define ENGINE_CELL_TREE_H

#include "EngineTypes.h"
#include "Singleton.h"
#include "Thread.h"
#include "Vector.h"

namespace engine {

class Pickable;
class SubSceneActor;
class View;

// The state of an object that is updated and drawn. Objects are updated after
// the ones that their cells are in
class Cell {
public:
    static const u32 State_None = 0;
    static const u32 State_Loading = 1;  // it can't be updated yet, or no view shows it
    static const u32 State_Active = 2;

    static const u32 c_allViews = 0xFFFFFFFF;

    Cell()
        : m_views(0), m_checkedFrame(0), m_unk8(0), m_unkC_0(0), m_hasScene(0), m_isAlwaysActive(0), m_unkC_3(0), m_unkC_4(0), m_isFree(0), m_group(0),
          m_layer(0), m_oldState(0), m_state(0), m_previous(NULL), m_next(NULL), m_parent(NULL), m_updatedFrame(0), m_object(NULL), m_chunk(0),
          m_previousFree(NULL), m_nextFree(NULL)
    {
    }

    void SetUnk8(u32 x) { m_unk8 = x; }

    // The views that can show the object, one bit for each
    u32 GetViews() const { return m_views; }
    void SetViews(u32 x)
    {
        if (m_views != x)
        {
            m_views = x;
            m_checkedFrame = 0;
        }
    }
    bbool IsUnkC_2() const { return m_isAlwaysActive; }
    Cell* GetParent() const { return m_parent; }
    u32 GetLayer() const { return m_layer; }
    u32 GetState() const { return m_state; }
    u32 GetOldState() const { return m_oldState; }
    bbool HasScene() const { return m_hasScene; }

    u32 m_views;
    u32 m_checkedFrame;
    u32 m_unk8;
    u32 m_unkC_0 : 1;
    u32 m_hasScene : 1;  // the object is a SubSceneActor
    u32 m_isAlwaysActive : 1;
    u32 m_unkC_3 : 1;
    u32 m_unkC_4 : 1;
    u32 m_isFree : 1;
    u32 m_group : 4;
    u32 m_layer : 4;
    u32 m_oldState : 2;
    u32 m_state : 2;
    u32 m_unkC_18 : 14;
    Cell* m_previous;  // in the list of the layer
    Cell* m_next;
    Cell* m_parent;
    Vector<Cell*> m_children;
    Vector<View*> m_shownBy;  // in this frame
    u32 m_updatedFrame;
    Pickable* m_object;
    u32 m_chunk;
    Cell* m_previousFree;
    Cell* m_nextFree;
};

// The cells of all objects. Most names are guesses
class CellTree : public Singleton<CellTree> {
public:
    // Has lists of cells, which are updated in the order of the lists
    class Layer {
    public:
        Layer();

        void Clear();
        void SetEnabled(bbool x);
        bbool IsEnabled() const;
        Vector<Cell*>& GetCells();
        void Insert(Cell* cell);
        void InsertAfter(Cell* previous, Cell* cell);
        void Remove(Cell* cell);
        Cell* GetFirst(u32 group) const;
        void Add(Cell* cell);

    private:
        static const u32 c_groupCount = 2;

        Vector<Cell*> m_cells;  // the ones for this frame
        Cell* m_first[c_groupCount];
        Cell* m_last[c_groupCount];
        bbool m_enabled;
    };

    CellTree();
    virtual ~CellTree();

    void Add(Pickable* object);
    void Remove(Pickable* object);
    void Activate(Pickable* object, bbool unk);
    void Deactivate(Pickable* object);
    void Deactivate(Cell* cell, Pickable* object) NEVER_INLINE;
    void Update(f32 time);
    void Draw();
    void EndFrame();
    void Attach(Cell* parent, Cell* child);
    void Detach(Cell* parent, Cell* child);
    void Detach(Cell* child);
    void DetachChildren(Cell* parent);
    Vector<View*>& GetViews(u32 i);
    void SetEnabled(bbool x);
    // For all layers until this one
    void SetEnabled(u32 last, bbool x);

private:
    static const u32 c_layerCount = 5;
    static const u32 c_chunkSize = 0x200;

    // Many cells that are allocated together
    struct Chunk {
        Cell* m_cells;
        Cell* m_firstFree;
        Cell* m_lastFree;
        u32 m_index;
    };

    struct Layers {
        Layers() : m_count(0) {}

        Layer& operator[](s32 i) { return m_layers[i]; }

        Layer m_layers[c_layerCount];
        u32 m_count;
    };

    struct AddFunction {
        inline void operator()(Cell* cell) const;

        CellTree* m_tree;
    };

    struct Group {
        Vector<Cell*> m_cells;
    };

    class Unk4 {
    public:
        virtual ~Unk4();

        u8 m_unk4[0x24];
    };

    void CheckViews();
    // Finds the cells that a view shows
    template <class I, class F>
    void CheckView(View* view, I first, I last, F function);
    void CheckAlwaysActive();
    void UpdateStates(u32 unk);
    void Insert(u32 layer, Cell* cell);
    void Remove(u32 layer, Cell* cell);
    void AddToLayer(Cell* cell) NEVER_INLINE;
    void UpdateObjects(f32 time, u32 layer, Cell* cell);
    void Load(Pickable* object);
    void Unk345BE4(Pickable* object);
    void Unk345BF8(Pickable* object);
    void UpdateObject(f32 time, Pickable* object, Cell* cell);
    void RemoveDeactivated();
    void MakeChunk(Chunk& chunk, u32 index);
    Cell* TakeCell();
    void FreeCell(Cell* cell);
    bbool IsReady(Cell* cell);
    void UpdateSceneBounds();
    void AddToSceneBounds(Pickable* object);

    Vector<Unk4> m_unk4;
    Layers m_unk10[3];
    Layers m_layers;
    Vector<Cell*> m_cells;
    Vector<Vector<Group> > m_groups;  // two that aren't used here
    Vector<Cell*> m_alwaysActive;
    bbool m_isUpdating;
    Vector<Pickable*> m_visible;
    bbool m_isDrawn;
    Vector<Cell*> m_unk2D8;
    Vector<Pickable*> m_deactivated;  // during the update
    Vector<Chunk> m_chunks;
    Vector<SubSceneActor*> m_subScenes;
    Vector<Pickable*> m_unk308;
    Vector<Cell*> m_unk314;
    Vector<Cell*> m_unk320;
    Mutex m_mutex;
};

}  // namespace engine

#endif  // ENGINE_CELL_TREE_H
