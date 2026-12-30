#ifndef ENGINE_AFTER_FX_COMPONENT_H
#define ENGINE_AFTER_FX_COMPONENT_H

#include "ActorComponent.h"
#include "ActorInput.h"

namespace engine {

class Texture;

// Refers to a picture
class TextureReference {
public:
    TextureReference() : m_texture(NULL) {}

private:
    Texture* m_texture;
};

// What the graphics code needs to draw the effect
class AfterFxParameters {
public:
    static const u32 c_textureCount = 4;
    static const u32 c_numberCount = 8;
    static const u32 c_colorCount = 2;

    AfterFxParameters();
    ~AfterFxParameters() { Clear(); }

    void Clear();
    void SetTexture(u32 i, const TextureReference& x);
    f32 GetFloat(u32 i) const { return m_floats[i]; }
    void SetFloat(u32 i, f32 x) { m_floats[i] = x; }
    void SetInt(u32 i, s32 x) { m_ints[i] = x; }
    void SetVector(u32 i, Vec3 x) { m_vectors[i] = x; }
    void SetColor(u32 i, Color x) { m_colors[i] = x; }
    void SetColor(Color x) { m_color = x; }

    TextureReference m_textures[c_textureCount];
    u32 m_type;
    Vector<f32> m_floats;
    Vector<s32> m_ints;
    Vector<Vec3> m_vectors;
    Vector<Color> m_colors;
    f32 m_unk44;
    bbool m_unk48;
    u32 m_unk4C;
    Color m_color;
    u32 m_blendMode;
    f32 m_colorDepth;
    f32 m_depth;
    u32 m_unk6C;
};

class AfterFxComponentTemplate;

// Changes the picture of what is behind it
class AfterFxComponent : public ActorComponent {
public:
    static const u32 c_id = 0x721E1295;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == ActorComponent::c_id;
    }

    AfterFxComponent();
    virtual ~AfterFxComponent();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AfterFxComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 1; }
    virtual bbool NeedsDraw() const { return 1; }
    virtual void Update(f32 time);
    virtual void Draw(void* unk);
    virtual void Load(u32 mode);
    virtual void ReceiveEvent(GameEvent* event);

private:
    // Something that changes while the effect is shown
    class Animation {
    public:
        virtual ~Animation();
        virtual void Update(f32 time) = 0;
    };

    const AfterFxComponentTemplate* GetTemplate() const;
    void SetInput(StringId name, f32 value)
    {
        for (u32 i = 0; i < m_inputs.size(); ++i)
        {
            ActorInput& input = m_inputs[i];
            if (input.m_name.Get() == name.Get())
            {
                input.m_float = value;
                break;
            }
        }
    }
    void SetInput(u32 id, f32 value)
    {
        for (u32 i = 0; i < m_inputs.size(); ++i)
        {
            ActorInput& input = m_inputs[i];
            if (input.m_name.Get() == id)
            {
                input.m_float = value;
                break;
            }
        }
    }
    void SetInput(StringId name, u32 value)
    {
        for (u32 i = 0; i < m_inputs.size(); ++i)
        {
            ActorInput& input = m_inputs[i];
            if (input.m_name.Get() == name.Get())
            {
                input.m_uint = value;
                break;
            }
        }
    }
    void SetColor(Color x) { m_color = x; }
    void Fade(f32 time);
    void UpdateBounds();

    AfterFxParameters* m_parameters;
    bbool m_isStopped;
    Color m_color;
    u32 m_blendMode;
    Animation* m_animation;
    Vector<ActorInput> m_inputs;
    u32 m_unk3C;
    LinkComponent* m_link;
    f32 m_time;
    bbool m_isRunning;
    bbool m_enabled;
};

class AfterFxComponentTemplate : public ActorComponentTemplate {
public:
    static const u32 c_id = 0x98781A09;

    // What it does to the actors that it is linked to
    enum FadeMode {
        FadeMode_None,
        FadeMode_Alpha,
        FadeMode_Wave  // it begins at the actor
    };

    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    f32 GetDepth() const { return m_depth; }
    f32 GetColorDepth() const { return m_colorDepth; }
    Color GetColor(u32 i) const { return m_colors[i]; }
    Vec3 GetVector(u32 i) const { return m_vectors[i]; }

    TextureReference m_texture;
    s32 m_type;
    u32 m_unk18;
    f32 m_colorDepth;
    f32 m_depth;
    u32 m_blendMode;
    Color m_color;
    Vector<f32> m_floats;
    Vector<s32> m_ints;
    Vector<Vec3> m_vectors;
    Vector<Color> m_colors;
    Vector<ActorInput::Description> m_inputs;
    Vector<InputFunction> m_functions;  // for the floats
    Color m_startColor;
    Color m_endColor;
    InputFunction m_colorFunction;
    u8 m_unkBC[0x18];
    s32 m_fadeMode;
    f32 m_waveSpeed;
    f32 m_fadeTime;
    bbool m_fadeIn;
    f32 m_duration;
    Vec2 m_minBounds;
    Vec2 m_maxBounds;
    bbool m_disableAtEnd;
};

inline const AfterFxComponentTemplate* AfterFxComponent::GetTemplate() const { return static_cast<const AfterFxComponentTemplate*>(m_template); }

}  // namespace engine

#endif  // ENGINE_AFTER_FX_COMPONENT_H
