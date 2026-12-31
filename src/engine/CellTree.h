#ifndef ENGINE_CELL_TREE_H
#define ENGINE_CELL_TREE_H

#include "EngineTypes.h"
#include "Thread.h"
#include "Vector.h"

namespace engine {

class Pickable;
class View;

// Objects are updated and drawn after the ones that their cells are in
class Cell {
public:
    void SetUnk8(u32 x) { m_unk8 = x; }
    static const u32 c_allViews = 0xFFFFFFFF;

    // The views that show the object, one bit for each
    u32 GetViews() const { return m_views; }
    void SetViews(u32 x)
    {
        if (m_views != x)
        {
            m_views = x;
            m_unk4 = 0;
        }
    }
    bbool IsUnkC_2() const { return m_unkC_2; }
    Cell* GetParent() const { return m_parent; }

private:
    u32 m_views;
    u32 m_unk4;
    u32 m_unk8;
    u32 m_unkC_0 : 2;
    u32 m_unkC_2 : 1;
    u32 m_unkC_3 : 29;
    u8 m_unk10[8];
    Cell* m_parent;
};

// The cells of all objects. Most names are guesses
class CellTree {
public:
    CellTree();
    virtual ~CellTree();

    void Attach(Cell* parent, Cell* child);
    void Detach(Cell* parent, Cell* child);
    Vector<View*>& GetViews(u32 i);
    void Add(Pickable* object);
    void Remove(Pickable* object);
    void Activate(Pickable* object, bbool unk);
    void Deactivate(Pickable* object);
    void Update(f32 time);
    void Draw();
    void EndFrame();

private:
    u8 m_unk4[0x328];
    Mutex m_mutex;
};

}  // namespace engine

#endif  // ENGINE_CELL_TREE_H
