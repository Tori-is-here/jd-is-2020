#include "Frise.h"
#include "Random.h"

namespace engine {

// Scatters the pictures of an atlas over the line, such as blades of grass. They
// have random sizes and places, but they are the same each time
void Frise::AddOverlay(FriseConfig* config, FriseConfig::Texture& texture, FriseEdges& edges)
{
    bbool hasPath = !texture.GetPath().IsDefault();
    if (!hasPath)
        return;
    Texture* resource = texture.m_material.GetTexture(0).Get();
    if (!resource)
        return;
    if (resource->NeedsUnk2D877C())
        resource->Unk2D877C();
    const TextureAtlas* atlas = resource->GetAtlas();
    if (!atlas)
        return;
    u32 count = atlas->GetCount();
    if (!count)
        return;

    f32 gap = 1.0f - Clamp(config->m_overlayDensity, 0.0f, 1.0f);
    u32 wave = 0;
    u32 colors[4];
    GetColors(texture, colors[1], colors[0]);
    colors[2] = colors[0];
    colors[3] = colors[1];
    for (u32 i = 0; i < m_builder->m_edgeCount; ++i)
    {
        const FriseEdge& edge = edges[i];
        if (edge.m_isCut || Unk27BF78(edge))
            continue;
        RandomGenerator random(0, u32(edge.m_length * AbsSingle(edge.m_startLow.m_x)));
        TextureShape shape(*atlas->GetShape(random.GetInteger(count - 1)));
        f32 textureWidth = shape[1].m_x - shape[0].m_x;
        f32 width = textureWidth * config->m_overlayScale;
        f32 height = (shape[1].m_y - shape[0].m_y) * config->m_overlayScale;
        f32 offset = textureWidth * f32(random.GetInteger(100));
        f32 side = random.GetFloat(-10.0f, 10.0f);
        f32 up = m_builder->m_unk1C.m_x * Modulo(random.GetFloat(0.0f, 10.0f), 1.0f);
        f32 along = 2.0f * random.GetFloat(0.0f, gap);
        while (along + width <= edge.m_length)
        {
            Vec2 positions[4];
            positions[0] = AddPairs(AddPairs(edge.m_startLow, edge.m_direction * along), edge.m_normal * up);
            positions[1] = AddPairs(positions[0], edge.m_normal * height);
            positions[2] = AddPairs(positions[0], edge.m_direction * width);
            positions[3] = AddPairs(positions[2], edge.m_normal * height);

            Vec2 from = shape[0];
            Vec2 to = shape[1];
            from.m_x += offset;
            to.m_x += offset;
            if (side <= 0.0f)
            {
                f32 x = from.m_x;
                from.m_x = to.m_x;
                to.m_x = x;
            }
            Vec2 texturePositions[4];
            texturePositions[0] = Vec2(from.m_x, to.m_y);
            texturePositions[1] = from;
            texturePositions[2] = to;
            texturePositions[3] = Vec2(to.m_x, from.m_y);
            AddOverlayQuad(positions, texturePositions, colors, wave + 1);
            wave = (wave + 1) % 8;

            along += Max(0.5f * width, 2.0f * random.GetFloat(0.0f, gap));
            shape = *atlas->GetShape(random.GetInteger(1000) % count);
            textureWidth = shape[1].m_x - shape[0].m_x;
            width = textureWidth * config->m_overlayScale * random.GetFloat(0.8f, 1.2f);
            height = (shape[1].m_y - shape[0].m_y) * config->m_overlayScale;
            offset = textureWidth * f32(random.GetInteger(100));
            side = random.GetFloat(-10.0f, 10.0f);
            up = m_builder->m_unk1C.m_x * Modulo(random.GetFloat(0.0f, 10.0f), 1.0f);
        }
    }
}

}  // namespace engine
