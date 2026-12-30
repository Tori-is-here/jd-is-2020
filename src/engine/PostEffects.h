#ifndef ENGINE_POST_EFFECTS_H
#define ENGINE_POST_EFFECTS_H

#include "Color.h"
#include "TextureReference.h"
#include "Vec.h"

namespace engine {

class Serializer;

// The effects that can change a finished picture, and their values. What some
// of them do isn't known yet, their names have their place in
// PostProcessParameters
class PostEffects {
public:
    struct Blur {
        Blur() { Reset(); }
        void Reset()
        {
            m_enabled = 0;
            m_factor = 0.0f;
            m_size = 8;
            m_quality = 1;
        }
        static const char* GetTypeName();
        void Serialize(Serializer& serializer, u32 flags);

        bbool m_enabled;
        f32 m_factor;  // how strong it is, isn't in the files
        u32 m_size;
        u32 m_quality;
    };

    struct Glow {
        Glow() { Reset(); }
        void Reset()
        {
            m_enabled = 0;
            m_factor = 0.0f;
            m_intensity = 1.0f;
            m_size = 8;
            m_quality = 1;
            m_unk14 = 0;
            m_unk18 = 0.0f;
            m_unk1C = 1.0f;
        }
        static const char* GetTypeName();
        void Serialize(Serializer& serializer, u32 flags);

        bbool m_enabled;
        f32 m_factor;
        f32 m_intensity;
        u32 m_size;
        u32 m_quality;
        bbool m_unk14;
        f32 m_unk18;
        f32 m_unk1C;
    };

    struct ColorChange {
        ColorChange() { Reset(); }
        void Reset()
        {
            m_enabled = 0;
            m_factor = 0.0f;
            m_unk8 = 1.0f;
            m_unkC = 0.0f;
            m_unk10 = 1.0f;
            m_unk14 = 0.0f;
            m_color = Color::White();
        }
        static const char* GetTypeName();
        void Serialize(Serializer& serializer, u32 flags);

        bbool m_enabled;
        f32 m_factor;
        f32 m_unk8;
        f32 m_unkC;
        f32 m_unk10;
        f32 m_unk14;
        Color m_color;
    };

    struct Effect60 {
        Effect60() { Reset(); }
        void Reset()
        {
            m_enabled = 0;
            m_factor = 0.0f;
        }
        static const char* GetTypeName();
        void Serialize(Serializer& serializer, u32 flags);

        bbool m_enabled;
        f32 m_factor;
    };

    struct Effect68 {
        Effect68() { Reset(); }
        void Reset()
        {
            m_enabled = 0;
            m_factor = 0.0f;
            m_unk8 = 2.0f;
        }
        static const char* GetTypeName();
        void Serialize(Serializer& serializer, u32 flags);

        bbool m_enabled;
        f32 m_factor;
        f32 m_unk8;
    };

    struct Effect74 {
        Effect74() { Reset(); }
        void Reset()
        {
            m_enabled = 0;
            m_factor = 0.0f;
            m_unk8 = 2.0f;
        }
        static const char* GetTypeName();
        void Serialize(Serializer& serializer, u32 flags);

        bbool m_enabled;
        f32 m_factor;
        f32 m_unk8;
    };

    struct Effect80 {
        Effect80() { Reset(); }
        void Reset()
        {
            m_enabled = 0;
            m_factor = 0.0f;
        }
        static const char* GetTypeName();
        void Serialize(Serializer& serializer, u32 flags);

        bbool m_enabled;
        f32 m_factor;
    };

    struct Effect88 {
        Effect88() { Reset(); }
        void Reset()
        {
            m_enabled = 0;
            m_factor = 0.0f;
            m_unk8 = 1.0f;
            m_unkC = Vec2(0.0f, 1.0f);
            m_unk14 = Vec2(1.0f, 1.0f);
            m_unk1C = Vec2(1.0f, 0.0f);
        }
        static const char* GetTypeName();
        void Serialize(Serializer& serializer, u32 flags);

        bbool m_enabled;
        f32 m_factor;
        f32 m_unk8;
        Vec2 m_unkC;
        Vec2 m_unk14;
        Vec2 m_unk1C;
    };

    struct EffectAC {
        EffectAC() { Reset(); }
        void Reset()
        {
            m_enabled = 0;
            m_factor = 0.0f;
            m_unk8 = 2.0f;
            m_unkC = 1.0f;
        }
        static const char* GetTypeName();
        void Serialize(Serializer& serializer, u32 flags);

        bbool m_enabled;
        f32 m_factor;
        f32 m_unk8;
        f32 m_unkC;
    };

    struct EffectBC {
        EffectBC() { Reset(); }
        void Reset()
        {
            m_enabled = 0;
            m_factor = 0.0f;
            m_unk8 = 0.0f;
            m_unkC = 0.0f;
        }
        static const char* GetTypeName();
        void Serialize(Serializer& serializer, u32 flags);

        bbool m_enabled;
        f32 m_factor;
        f32 m_unk8;
        f32 m_unkC;
    };

    struct EffectCC {
        EffectCC() { Reset(); }
        void Reset()
        {
            m_enabled = 0;
            m_factor = 0.0f;
            m_unk8 = 0.5f;
            m_unkC = 0;
            m_unk10 = 0.5f;
            m_unk14 = 2.0f;
            m_texture.Clear();
            m_unk18 = 0.2f;
        }
        static const char* GetTypeName();
        void Serialize(Serializer& serializer, u32 flags);

        bbool m_enabled;
        f32 m_factor;
        f32 m_unk8;
        bbool m_unkC;
        f32 m_unk10;
        f32 m_unk14;
        f32 m_unk18;
        TextureReference m_texture;
    };

    struct EffectEC {
        EffectEC() { Reset(); }
        void Reset()
        {
            m_enabled = 0;
            m_factor = 0.0f;
            m_unk8 = 0.5f;
        }
        static const char* GetTypeName();
        void Serialize(Serializer& serializer, u32 flags);

        bbool m_enabled;
        f32 m_factor;
        f32 m_unk8;
    };
};

// What the graphics code needs to draw them
class PostProcessParameters {
public:
    PostProcessParameters() { Reset(); }
    ~PostProcessParameters() {}

    void Reset()
    {
        m_blur.Reset();
        m_glow.Reset();
        m_colorChange.Reset();
        m_effect60.Reset();
        m_effect68.Reset();
        m_effect74.Reset();
        m_effect80.Reset();
        m_effect88.Reset();
        m_effectAC.Reset();
        m_effectBC.Reset();
        m_effectCC.Reset();
        m_effectEC.Reset();
        m_factor = 0.0f;
    }

    // Uses the effects that aren't used yet
    void Add(const PostProcessParameters& x);
    bbool HasEffect60() const { return m_effect60.m_enabled; }
    void DisableEffect60() { m_effect60.m_enabled = 0; }

    void SetFactor(f32 x);
    void SetBlur(PostEffects::Blur x);
    void SetGlow(PostEffects::Glow x);
    void SetColorChange(PostEffects::ColorChange x);
    void SetEffect60(PostEffects::Effect60 x);
    void SetEffect68(PostEffects::Effect68 x);
    void SetEffect74(PostEffects::Effect74 x);
    void SetEffect80(PostEffects::Effect80 x);
    void SetEffect88(PostEffects::Effect88 x);
    void SetEffectAC(PostEffects::EffectAC x);
    void SetEffectBC(PostEffects::EffectBC x);
    void SetEffectCC(PostEffects::EffectCC x);
    void SetEffectEC(PostEffects::EffectEC x);

private:
    TextureReference m_textures[2];
    PostEffects::Blur m_blur;
    PostEffects::Glow m_glow;
    PostEffects::ColorChange m_colorChange;
    PostEffects::Effect60 m_effect60;
    PostEffects::Effect68 m_effect68;
    PostEffects::Effect74 m_effect74;
    PostEffects::Effect80 m_effect80;
    PostEffects::Effect88 m_effect88;
    PostEffects::EffectAC m_effectAC;
    PostEffects::EffectBC m_effectBC;
    PostEffects::EffectCC m_effectCC;
    PostEffects::EffectEC m_effectEC;
    f32 m_factor;  // for all of them
};

}  // namespace engine

#endif  // ENGINE_POST_EFFECTS_H
