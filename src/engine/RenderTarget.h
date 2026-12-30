#ifndef ENGINE_RENDER_TARGET_H
#define ENGINE_RENDER_TARGET_H

#include "EngineTypes.h"
#include "Vector.h"

namespace engine {

class Texture;

// A part of the screen, in pixels
struct ScreenArea {
    s32 m_left;
    s32 m_top;
    s32 m_right;
    s32 m_bottom;
};

// A texture that things are drawn to
class RenderTarget {
public:
    RenderTarget();
    ~RenderTarget() {}

    void Load();
    void Unload();
    void Begin();
    void End();
    // Frees the memory
    void Release();
    void SetSize(f32 width, f32 height);

    ScreenArea m_area;
    u32 m_unk10;
    u32 m_unk14;
    u32 m_unk18;
    bool m_unk1C;
    u32 m_color;  // before anything is drawn
    Texture* m_texture;
    u32 m_unk28;
};

class RenderTargetList {
public:
    RenderTargetList();
    ~RenderTargetList();

    void Clear();
    void Add(RenderTarget* target);
    // Deletes it too
    void Remove(RenderTarget* target);

private:
    static Vector<RenderTarget*>::Iterator Find(Vector<RenderTarget*>::Iterator i, Vector<RenderTarget*>::Iterator end, RenderTarget* target)
    {
        for (; i != end; ++i)
        {
            if (*i == target)
                return i;
        }
        return end;
    }

    u32 m_count;
    Vector<RenderTarget*> m_targets;
};

}  // namespace engine

#endif  // ENGINE_RENDER_TARGET_H
