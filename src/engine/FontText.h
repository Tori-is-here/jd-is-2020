#ifndef ENGINE_FONT_TEXT_H
#define ENGINE_FONT_TEXT_H

#include "FontTemplate.h"
#include "Mesh.h"
#include "String8.h"
#include "Vector.h"

namespace engine {

struct FontEffect;
struct ScreenArea;

// Changes the characters of a text while an effect is played
class FontEffectPlayer {
public:
    FontEffectPlayer();

    void Update(f32 time);
    // The position is from 0 to 1, and different for each character. The
    // corners start at the top left one and are in clockwise order. The first
    // color is the one of the left, or of the bottom corners
    void Apply(f32 position, Vec3& a, Vec3& b, Vec3& c, Vec3& d, Vec2& textureA, Vec2& textureB, Vec2& textureC, Vec2& textureD,
               ColorInteger& firstColor, ColorInteger& secondColor, const Vec2& size, const Vec3& origin);
    // Whether the top and the bottom corners have different colors
    bbool IsVertical() const;

    bbool IsFinished() const { return m_isFinished; }
    const FontEffect* GetEffect() const { return m_effect; }

private:
    void Stop()
    {
        m_strength = 0.0f;
        m_isFinished = 1;
        m_isPlaying = 0;
    }
    void ApplyScale(f32 position, Vec3& a, Vec3& b, Vec3& c, Vec3& d);
    void ApplyRotation(f32 position, Vec3& a, Vec3& b, Vec3& c, Vec3& d);
    void ApplyAppearance(f32 position, Vec3& a, Vec3& b, Vec3& c, Vec3& d, ColorInteger& color);
    void ApplyHorizontalFade(Vec3& a, Vec3& b, Vec3& c, Vec3& d, Vec2& textureA, Vec2& textureB, Vec2& textureC, Vec2& textureD,
                             const Vec2& size, ColorInteger& left, ColorInteger& right, const Vec3& origin);
    void ApplyVerticalFade(Vec3& a, Vec3& b, Vec3& c, Vec3& d, Vec2& textureA, Vec2& textureB, Vec2& textureC, Vec2& textureD,
                           const Vec2& size, ColorInteger& bottom, ColorInteger& top, const Vec3& origin);

    const FontEffect* m_effect;
    bbool m_isPlaying;
    bbool m_isFinished;
    f32 m_time;
    f32 m_strength;
    u32 m_unk14;
};

// A text with one font. It has a mesh for each texture of the font
class FontText : public Primitive {
public:
    struct EffectNode {
        FontEffectPlayer* m_player;
        EffectNode* m_next;
    };

    FontText();
    virtual ~FontText();
    virtual void Draw(const RenderContext& context, GfxAdapter& gfx);

    void SetEffects(EffectNode* x);
    void SetText(const String8& text);
    void AddText(const String8& text);
    void SetFont(FontTemplate* x);
    void SetOffset(const Vec2& x);
    // The characters from first to last get the width of the sample
    void SetSample(char x);
    void SetFirst(char x);
    void SetLast(char x);

private:
    void GetMatrix(Matrix44& result) const;
    void SetClip(GfxAdapter& gfx, const Vec2& offset) const;
    void UpdateMeshes();
    void DrawMeshes(const RenderContext& context, GfxAdapter& gfx);
    void ClearMeshes();

    String8 m_text;
    FontTemplate* m_font;
    f32 m_size;  // -1 for the size of the font
    Color m_color;
    Vec2 m_shadowOffset;
    Color m_shadowColor;
    Vec3 m_position;
    Vec2 m_offset;
    Vec2 m_scale;
    Vec3 m_origin;
    f32 m_angle;
    char m_sample;
    char m_first;
    char m_last;
    bbool m_hasOutline;
    f32 m_outlineWidth;
    Color m_outlineColor;
    EffectNode* m_effects;
    Vec2 m_effectSize;
    bbool m_isChanged;
    Aabb m_clip;
    Vector<BoundedMesh*> m_meshes;
    Vector<s32> m_counts;  // of the characters in each mesh
    Vector<f32> m_progress;  // of each character
    bbool m_hasProgress;
    Color m_progressColor;
    u32 m_blendMode;
    u32 m_current;  // the character whose progress changes
};

}  // namespace engine

#endif  // ENGINE_FONT_TEXT_H
