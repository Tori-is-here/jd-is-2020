#ifndef ENGINE_MASK_RESOLVER_H
#define ENGINE_MASK_RESOLVER_H

#include "Color.h"
#include "Mesh.h"

namespace engine {

// Uses the light that was drawn so far as a mask. The names are guesses
class MaskResolver : public Primitive {
public:
    MaskResolver()
        : Primitive(1), m_unk30(0), m_hasFrontLight(1), m_hasBackLight(1), m_clearsFrontLight(0), m_frontLightColor(0.0f, 0.0f, 0.0f, 1.0f),
          m_clearsBackLight(0), m_backLightColor(0.0f, 0.0f, 0.0f, 1.0f), m_isFrontLightInverted(0), m_isBackLightInverted(0), m_blurSize(1),
          m_blurQuality(8)
    {
    }

    virtual void Draw(const RenderContext& context, GfxAdapter& gfx);

    void SetHasFrontLight(bbool x) { m_hasFrontLight = x; }
    void SetHasBackLight(bbool x) { m_hasBackLight = x; }
    void SetClearFrontLight(bbool clears, const Color& color)
    {
        m_clearsFrontLight = clears;
        m_frontLightColor = color;
    }
    void SetClearBackLight(bbool clears, const Color& color)
    {
        m_clearsBackLight = clears;
        m_backLightColor = color;
    }
    void SetFrontLightInverted(bbool x) { m_isFrontLightInverted = x; }
    void SetBackLightInverted(bbool x) { m_isBackLightInverted = x; }
    void SetBlurSize(u32 x) { m_blurSize = x; }
    void SetBlurQuality(u32 x) { m_blurQuality = x; }

    bbool HasFrontLight() const { return m_hasFrontLight; }

private:
    friend class GfxAdapter;

    u32 m_unk30;
    bbool m_hasFrontLight;
    bbool m_hasBackLight;
    bbool m_clearsFrontLight;
    Color m_frontLightColor;
    bbool m_clearsBackLight;
    Color m_backLightColor;
    bbool m_isFrontLightInverted;
    bbool m_isBackLightInverted;
    u32 m_blurSize;
    u32 m_blurQuality;
};

}  // namespace engine

#endif  // ENGINE_MASK_RESOLVER_H
