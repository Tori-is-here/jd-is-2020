#include "FontText.h"

#include "GfxAdapter.h"
#include "SmallVector.h"
#include "Texture.h"
#include "UITextManager.h"
#include "Utf8.h"

namespace engine {

FontText::FontText()
    : Primitive(0), m_font(NULL), m_size(-1.0f), m_color(Color::White()), m_shadowOffset(Vec2::c_zero), m_shadowColor(Color::Black()),
      m_position(Vec3::c_zero), m_offset(Vec2::c_zero), m_scale(Vec2(1.0f, 1.0f)), m_angle(0.0f), m_sample('\0'), m_first('\0'),
      m_last('\0'), m_hasOutline(0), m_outlineWidth(1.0f), m_outlineColor(Color::Black()), m_effects(NULL), m_isChanged(1),
      m_hasProgress(0), m_progressColor(Color::White()), m_blendMode(2), m_current(0)
{
    m_clip.SetEmpty();
}

FontText::~FontText() { ClearMeshes(); }

void FontText::GetMatrix(Matrix44& result) const
{
    Matrix44 matrix;
    matrix.SetRotationZ(m_angle);
    matrix.Scale(Vec3(m_scale, 1.0f));
    matrix.SetPosition(Vec3(m_offset.m_x, m_offset.m_y, 0.0f));
    Matrix44 translation;
    Vec3 position = m_position + m_origin;
    translation.SetTranslation(position);
    Multiply(result, matrix, translation);
}

static inline void Include(ScreenArea& area, s32 x, s32 y)
{
    if (area.m_left > x)
        area.m_left = x;
    if (area.m_right < x)
        area.m_right = x;
    if (area.m_top > y)
        area.m_top = y;
    if (area.m_bottom < y)
        area.m_bottom = y;
}

static inline s32 Clamp(s32 x, s32 low, s32 high) { return Min(high, Max(x, low)); }

void FontText::SetClip(GfxAdapter& gfx, const Vec2& offset) const
{
    if (m_clip.IsValid())
    {
        Viewport viewport;
        gfx.GetViewport(viewport);
        Vec3 position;
        ScreenArea area;
        gfx.Project2D(Vec3(m_clip.GetMin(), m_position.m_z), position);
        s32 x = s32(position.m_x + offset.m_x);
        s32 y = s32(position.m_y + offset.m_y);
        area.m_left = x;
        area.m_right = x;
        area.m_top = y;
        area.m_bottom = y;
        gfx.Project2D(Vec3(m_clip.GetMax(), m_position.m_z), position);
        x = s32(position.m_x + offset.m_x);
        y = s32(position.m_y + offset.m_y);
        Include(area, x, y);
        gfx.Project2D(Vec3(Merge(m_clip.GetMin(), m_clip.GetMax()), m_position.m_z), position);
        x = s32(position.m_x + offset.m_x);
        y = s32(position.m_y + offset.m_y);
        Include(area, x, y);
        gfx.Project2D(Vec3(Merge(m_clip.GetMax(), m_clip.GetMin()), m_position.m_z), position);
        x = s32(position.m_x + offset.m_x);
        y = s32(position.m_y + offset.m_y);
        Include(area, x, y);
        area.m_left = Clamp(area.m_left, s32(viewport.m_x), s32(viewport.m_x + viewport.m_width));
        area.m_right = Clamp(area.m_right, s32(viewport.m_x), s32(viewport.m_x + viewport.m_width));
        area.m_top = Clamp(area.m_top, s32(viewport.m_y), s32(viewport.m_y + viewport.m_height));
        area.m_bottom = Clamp(area.m_bottom, s32(viewport.m_y), s32(viewport.m_y + viewport.m_height));
        area.m_right += 2;
        gfx.SetClipRectangle(&area);
    }
}

typedef SmallVector<MeshVertex*, 1, 5> VertexPointers;

// Adds a vertex to one of the meshes
static inline void Write(VertexPointers& vertices, u32 page, const Vec3& position, const Vec2& texturePosition, u32 color)
{
    MeshVertex* vertex = vertices[page];
    vertex->m_position = position;
    vertex->m_texturePosition = texturePosition;
    vertex->m_color = ColorInteger(color);
    ++vertices[page];
}

static inline f32 AtLeast(const f32& low, const f32& x) { return Max(low, x); }

static inline void CreateBuffers(Mesh* mesh, u32 characterCount)
{
    Mesh::VertexFormat vertices;
    vertices.m_count = characterCount * 6;
    vertices.m_format = VertexArray::Format_Unk7;
    vertices.m_size = sizeof(MeshVertex);
    vertices.m_bufferCount = 0;
    vertices.m_unk10 = 5;
    Mesh::IndexFormat indices;
    indices.m_count = 0;
    indices.m_unk4 = 0;
    indices.m_unk8 = 0;
    indices.m_unkC = 0;
    mesh->CreateBuffers(MeshKey(), vertices, indices);
}

static inline u32 GetBits(f32 x) { return reinterpret_cast<u32&>(x); }

void FontText::UpdateMeshes()
{
    while (m_effects)
    {
        if (!m_effects->m_player->IsFinished())
            break;
        m_effects = m_effects->m_next;
    }
    if (!m_isChanged && !m_effects)
        return;
    m_isChanged = 0;
    const char* text = m_text.CStr();
    f32 scale = m_font->GetScale(m_size);
    s32 width = m_font->GetCommon().m_width;
    s32 height = m_font->GetCommon().m_height;
    u32 color = ColorInteger(Color::White()).GetValue();
    s32 pageCount = m_font->GetTextureCount();
    SmallVector<s32, 1, 5> counts;
    counts.Resize(pageCount);
    for (s32 i = 0; i < pageCount; ++i)
        counts[u32(s32(i))] = 0;

    const char* p = text;
    bbool isEmpty = 1;
    while (*p)
    {
        const FontTemplate::Character* character = m_font->FindCharacter(ReadCharacter(p));
        if (character)
        {
            isEmpty = 0;
            ++counts[character->m_page];
        }
    }
    if (isEmpty)
    {
        ClearMeshes();
        return;
    }

    s32 oldCount = m_meshes.size();
    s32 removed = Max<s32>(0, oldCount - pageCount);
    s32 added = Max<s32>(0, pageCount - oldCount);
    if (removed)
    {
        for (s32 i = pageCount; i < oldCount; ++i)
            delete m_meshes[i];
        m_meshes.resize(pageCount);
        m_counts.resize(pageCount);
    }
    else if (added)
    {
        m_meshes.resize(pageCount);
        m_counts.resize(pageCount, 0);
        for (s32 i = oldCount; i < pageCount; ++i)
        {
            m_meshes[i] = new (Allocate(sizeof(BoundedMesh), MemoryId_Actor)) BoundedMesh;
            m_counts[i] = counts[i];
            CreateBuffers(m_meshes[i], counts[i]);
        }
    }
    for (s32 i = 0; i < oldCount; ++i)
    {
        s32 count = counts[i];
        if (count != m_counts[i])
        {
            m_meshes[i]->DestroyBuffers(1);
            m_counts[i] = count;
            CreateBuffers(m_meshes[i], count);
        }
    }

    VertexPointers vertices;
    vertices.Resize(pageCount);
    for (s32 i = 0; i < pageCount; ++i)
    {
        BoundedMesh* mesh = m_meshes[i];
        mesh->LockVertices(reinterpret_cast<void*&>(vertices[i]));
        mesh->ClearBounds();
    }

    f32 y = scale * m_font->GetCommon().m_lineHeight + -m_offset.m_y;
    f32 x = -m_offset.m_x;
    f32 z = 0.0f;
    f32 fixedWidth = 0.0f;
    if (m_sample)
    {
        const FontTemplate::Character* character = m_font->FindCharacter(m_sample);
        if (character)
            fixedWidth = scale * character->m_advance;
    }
    u32 index = 0;
    if (!m_effects)
    {
        while (*text)
        {
            s32 code = ReadCharacter(text);
            const FontTemplate::Character* character = m_font->FindCharacter(code);
            if (!character)
                continue;
            f32 left = (0.5f + character->m_x) / width;
            f32 top = (0.5f + character->m_y) / height;
            f32 right = left + f32(character->m_width) / width;
            f32 bottom = top + f32(character->m_height) / height;
            f32 advance = scale * character->m_advance;
            f32 characterWidth = scale * character->m_width;
            f32 characterHeight = scale * character->m_height;
            f32 offsetX = scale * character->m_offsetX;
            f32 offsetY = scale * character->m_offsetY;
            s32 page = character->m_page;
            if (0.0f != fixedWidth && code >= m_first && (!m_last || code <= m_last))
            {
                offsetX += AtLeast(0.0f, 0.5f * (fixedWidth - advance));
                advance = fixedWidth;
            }
            f32 minX = x + offsetX;
            f32 maxX = offsetX + (x + characterWidth);
            f32 maxY = y - offsetY;
            f32 minY = y - characterHeight - offsetY;
            Vec2 progress(1.0f / (0.01f + m_progress[index]), 0.0f);
            Write(vertices, page, Vec3(minX, maxY, z), Vec2(left, top), color);
            Write(vertices, page, Vec3(maxX, maxY, z), Vec2(right, top), color);
            Write(vertices, page, Vec3(maxX, minY, z), Vec2(right, bottom), color);
            Write(vertices, page, Vec3(minX, minY, z), Vec2(left, bottom), color);
            Write(vertices, page, Vec3(minX, maxY, z), Vec2(left, top), color);
            Write(vertices, page, Vec3(maxX, minY, z), Vec2(right, bottom), color);
            Aabb bounds(Vec2(minX, minY), Vec2(maxX, maxY));
            m_meshes[page]->AddBounds(bounds, z);
            x += scale * m_font->GetInfo().m_outline + advance;
            ++index;
        }
    }
    else
    {
        Vec3 origin = m_origin;
        if (m_clip.IsValid())
        {
            origin = m_position + m_origin - Vec3(m_clip.GetMin().m_x, m_clip.GetMin().m_y, m_position.m_z);
            if (m_scale.m_x > 0.0f && m_scale.m_y != 0.0f)
                origin = origin / Vec3(m_scale, 1.0f);
        }
        while (*text)
        {
            s32 code = ReadCharacter(text);
            const FontTemplate::Character* character = m_font->FindCharacter(code);
            if (!character)
                continue;
            f32 left = (0.5f + character->m_x) / width;
            f32 top = (0.5f + character->m_y) / height;
            f32 right = left + f32(character->m_width) / width;
            f32 bottom = top + f32(character->m_height) / height;
            f32 advance = scale * character->m_advance;
            f32 characterWidth = scale * character->m_width;
            f32 characterHeight = scale * character->m_height;
            f32 offsetX = scale * character->m_offsetX;
            f32 offsetY = scale * character->m_offsetY;
            s32 page = character->m_page;
            if (0.0f != fixedWidth && code >= m_first && (!m_last || code <= m_last))
            {
                offsetX += AtLeast(0.0f, 0.5f * (fixedWidth - advance));
                advance = fixedWidth;
            }
            // Something that is different for each character
            u32 bits = GetBits(characterHeight + (characterWidth + (x + y)));
            f32 position = f32((character->m_id | bits) & 0xFF) / 255.0f;

            Vec3 a(x + offsetX, y - offsetY, z);
            Vec3 b(offsetX + (x + characterWidth), y - offsetY, z);
            Vec3 c(offsetX + (x + characterWidth), y - characterHeight - offsetY, z);
            Vec3 d(x + offsetX, y - characterHeight - offsetY, z);
            ColorInteger firstColor(color);
            ColorInteger secondColor(color);
            Vec2 textureA(left, top);
            Vec2 textureB(right, top);
            Vec2 textureC(right, bottom);
            Vec2 textureD(left, bottom);
            bbool isVertical = 0;
            for (EffectNode* node = m_effects; node; node = node->m_next)
            {
                node->m_player->Apply(position, a, b, c, d, textureA, textureB, textureC, textureD, firstColor, secondColor, m_effectSize,
                                      origin);
                isVertical |= node->m_player->IsVertical();
            }

            Vec2 progress(1.0f / (0.01f + m_progress[0]), 0.0f);
            Aabb bounds;
            if (isVertical)
            {
                Write(vertices, page, d, textureD, firstColor.GetValue());
                Write(vertices, page, a, textureA, secondColor.GetValue());
                Write(vertices, page, b, textureB, secondColor.GetValue());
                Write(vertices, page, c, textureC, firstColor.GetValue());
                Write(vertices, page, d, textureD, firstColor.GetValue());
                Write(vertices, page, b, textureB, secondColor.GetValue());
                bounds.SetMin(reinterpret_cast<const Vec2&>(c));
                bounds.SetMax(reinterpret_cast<const Vec2&>(a));
            }
            else
            {
                Write(vertices, page, a, textureA, firstColor.GetValue());
                Write(vertices, page, b, textureB, secondColor.GetValue());
                Write(vertices, page, c, textureC, secondColor.GetValue());
                Write(vertices, page, d, textureD, firstColor.GetValue());
                Write(vertices, page, a, textureA, firstColor.GetValue());
                Write(vertices, page, c, textureC, secondColor.GetValue());
                bounds.SetMin(reinterpret_cast<const Vec2&>(d));
                bounds.SetMax(reinterpret_cast<const Vec2&>(b));
            }
            m_meshes[page]->AddBounds(bounds, z);
            x += scale * m_font->GetInfo().m_outline + advance;
        }
        // Effects that don't change need to be applied only once
        EffectNode* node = m_effects;
        while (node)
        {
            if (!node->m_player->GetEffect()->m_unk20)
                break;
            node = node->m_next;
        }
        if (!node)
            m_effects = NULL;
    }
    for (u32 i = 0; i < m_meshes.size(); ++i)
        m_meshes[i]->UnlockVertices();
}

static inline bbool Overlaps(const Aabb& a, Aabb b)
{
    if (!((a.GetMax().m_x > b.GetMin().m_x && a.GetMax().m_x < b.GetMax().m_x)
          || (a.GetMin().m_x > b.GetMin().m_x && a.GetMin().m_x < b.GetMax().m_x)
          || (b.GetMax().m_x > a.GetMin().m_x && b.GetMax().m_x < a.GetMax().m_x)
          || (b.GetMin().m_x > a.GetMin().m_x && b.GetMin().m_x < a.GetMax().m_x)))
        return 0;
    if (!((a.GetMax().m_y > b.GetMin().m_y && a.GetMax().m_y < b.GetMax().m_y)
          || (a.GetMin().m_y > b.GetMin().m_y && a.GetMin().m_y < b.GetMax().m_y)
          || (b.GetMax().m_y > a.GetMin().m_y && b.GetMax().m_y < a.GetMax().m_y)
          || (b.GetMin().m_y > a.GetMin().m_y && b.GetMin().m_y < a.GetMax().m_y)))
        return 0;
    return 1;
}

void FontText::DrawMeshes(const RenderContext& context, GfxAdapter& gfx)
{
    f32 lineHeight = m_font->GetCommon().m_lineHeight;
    f32 scale = m_font->GetScale(m_size);
    Matrix44 matrix;
    GetMatrix(matrix);
    Viewport viewport;
    gfx.GetViewport(viewport);
    Aabb screen(Vec2(viewport.m_x, viewport.m_y), Vec2(viewport.m_x + viewport.m_width, viewport.m_y + viewport.m_height));
    for (u32 i = 0; i < m_meshes.size(); ++i)
    {
        BoundedMesh* mesh = m_meshes[i];
        Vec3 min = GetXyz(Transform(Vec3(mesh->GetBounds().GetMin(), mesh->GetDepth()), matrix));
        Vec3 max(mesh->GetBounds().GetMax().m_x, mesh->GetBounds().GetMax().m_y, mesh->GetDepth());
        max = GetXyz(Transform(max, matrix));
        gfx.Project2D(min, min);
        gfx.Project2D(max, max);
        Aabb bounds(reinterpret_cast<const Vec2&>(min), reinterpret_cast<const Vec2&>(max));
        if (!Overlaps(screen, bounds))
            continue;
        Texture* texture = m_font->GetTexture(i);
        if (!texture->IsLoaded() || !gfx.UnkB8())
            continue;

        Vec4 parameters;
        parameters.m_x = 0.0f;
        parameters.m_y = 0.0f;
        parameters.m_z = 0.0f;
        parameters.m_w = 0.0f;
        if (m_hasOutline)
            parameters.m_x = 1.0f / m_outlineWidth;
        gfx.SetBlending(m_blendMode);
        if (!IsNearlyEqual(m_shadowOffset, Vec2::c_zero, 0.00001f))
        {
            SetClip(gfx, m_shadowOffset);
            Matrix44 shadowMatrix = matrix;
            f32 size = lineHeight / 150.0f;
            f32 distance = 3.0f * scale * size;
            shadowMatrix[3] = shadowMatrix[3] + MakeVec4(distance * m_shadowOffset.m_x, distance * -m_shadowOffset.m_y, 0.0f, 0.0f);
            gfx.SetTransform(3, shadowMatrix);
            gfx.SetTexture(0, texture, 1);
            gfx.SetFontShader(0, 0, parameters, m_outlineColor, m_hasProgress, m_progressColor);
            gfx.ApplyParameters(m_shadowColor);
            gfx.SetVertexBuffer(mesh->GetVertexBuffer());
            gfx.DrawPrimitives(4, 0, mesh->GetVertexBuffer()->GetCount());
        }
        SetClip(gfx, Vec2::c_zero);
        gfx.SetTexture(0, texture, 1);
        gfx.SetFontShader(0, m_hasOutline, parameters, m_outlineColor, m_hasProgress, m_progressColor);
        gfx.ApplyParameters(m_color);
        gfx.SetTransform(3, matrix);
        gfx.SetVertexBuffer(mesh->GetVertexBuffer());
        gfx.DrawPrimitives(4, 0, mesh->GetVertexBuffer()->GetCount());
        if (!m_hasProgress)
            continue;

        // Draws the part that is before the progress again, with the other color
        u32 count = mesh->GetVertexBuffer()->GetCount() / 6;
        s32 current = m_current;
        if (current < m_progress.size() && m_progress[current] < 1.0f && 0.0f == m_progress[current] && current == 0)
            current = -1;
        if (current != -1)
        {
            s32 border = (current == count - 1) + 1;
            const MeshVertex* vertices = static_cast<const MeshVertex*>(mesh->GetVertexBuffer()->GetData());
            Vec3 from = vertices[current * 6 + 2].m_position * Vec3(m_scale, 1.0f);
            Vec3 to = vertices[(current + 1) * 6 + 2].m_position * Vec3(m_scale, 1.0f);
            f32 progress = current < m_progress.size() ? m_progress[current] : 0.0f;
            f32 x = border + (progress * Abs(to.m_x - from.m_x) + (m_position.m_x + from.m_x));
            f32 y = m_position.m_y;
            Vec3 topLeft;
            gfx.Project2D(Vec3(m_position.m_x, scale * m_font->GetCommon().m_lineHeight + y, 0.0f), topLeft);
            Vec3 bottomRight;
            gfx.Project2D(Vec3(x, y, 0.0f), bottomRight);
            ScreenArea area;
            area.m_left = s32(topLeft.m_x);
            area.m_top = s32(topLeft.m_y);
            area.m_right = s32(bottomRight.m_x);
            area.m_bottom = s32(bottomRight.m_y);
            gfx.SetClipRectangle(&area);
            Color color(m_progressColor);
            color.SetAlpha(m_color.GetAlpha());
            gfx.ApplyParameters(color);
            gfx.DrawPrimitives(4, 0, mesh->GetVertexBuffer()->GetCount());
            gfx.ApplyParameters(m_color);
            area.m_left = s32(viewport.m_x);
            area.m_top = s32(viewport.m_y);
            area.m_right = gfx.GetScreenWidth();
            area.m_bottom = gfx.GetScreenHeight();
            gfx.SetClipRectangle(&area);
        }
    }
    if (m_clip.IsValid())
        gfx.SetClipRectangle(NULL);
}

void FontText::ClearMeshes()
{
    for (BoundedMesh** i = &m_meshes[0]; i != &m_meshes[0] + m_meshes.size(); ++i)
        delete *i;
    m_meshes.RemoveAll();
    m_counts.RemoveAll();
}

void FontText::Draw(const RenderContext& context, GfxAdapter& gfx)
{
    UpdateMeshes();
    DrawMeshes(context, gfx);
}

void FontText::SetEffects(EffectNode* x) { m_effects = x; }

void FontText::SetText(const String8& text)
{
    if (text != m_text)
    {
        m_text = text;
        m_isChanged = 1;
        m_progress.clear();
        m_progress.resize(m_text.GetLength(), 0.0f);
    }
}

void FontText::AddText(const String8& text)
{
    if (!text.IsEmpty())
    {
        m_text += text;
        m_progress.resize(m_text.GetLength(), 0.0f);
        m_isChanged = 1;
    }
}

void FontText::SetFont(FontTemplate* x)
{
    if (x != m_font)
    {
        m_font = x;
        m_isChanged = 1;
    }
}

void FontText::SetOffset(const Vec2& x)
{
    if (Differ(x, m_offset))
    {
        m_offset = x;
        m_isChanged = 1;
    }
}

void FontText::SetSample(char x)
{
    if (m_sample != x)
    {
        m_sample = x;
        m_isChanged = 1;
    }
}

void FontText::SetFirst(char x)
{
    if (m_first != x)
    {
        m_first = x;
        m_isChanged = 1;
    }
}

void FontText::SetLast(char x)
{
    if (m_last != x)
    {
        m_last = x;
        m_isChanged = 1;
    }
}

// The same as Mix, but compiled in another way
static inline f32 MixValues(const f32& a, const f32& b, f32 position)
{
    f32 from = a;
    f32 to = b;
    return position * (to - from) + from;
}

FontEffectPlayer::FontEffectPlayer() : m_isPlaying(0), m_isFinished(0), m_time(0.0f), m_strength(0.0f), m_unk14(0) { m_effect = NULL; }

void FontEffectPlayer::ApplyScale(f32 position, Vec3& a, Vec3& b, Vec3& c, Vec3& d)
{
    f32 low = m_effect->m_unk28;
    f32 high = m_effect->m_unk2C;
    f32 wave = Sin(6.2831855f * (m_time * MixValues(m_effect->m_unk18, m_effect->m_unk1C, position) + position));
    f32 scale = m_strength * Mix(low, high, 0.5f * (1.0f + wave)) + 1.0f;
    Vec3 center = 0.25f * (a + b + c + d);
    a = center + scale * (a - center);
    b = center + scale * (b - center);
    c = center + scale * (c - center);
    d = center + scale * (d - center);
}

static inline void Rotate(Vec3& result, const Vec3& x, f32 cos, f32 sin)
{
    result.m_x = cos * x.m_x - sin * x.m_y;
    result.m_y = sin * x.m_x + cos * x.m_y;
    result.m_z = x.m_z;
}

void FontEffectPlayer::ApplyRotation(f32 position, Vec3& a, Vec3& b, Vec3& c, Vec3& d)
{
    f32 amount = m_effect->m_unk34;
    f32 angle = m_strength * (Sin(6.2831855f * (m_time * MixValues(m_effect->m_unk18, m_effect->m_unk1C, position) + position)) * amount);
    f32 cos = Cos(angle);
    f32 sin = Sin(angle);
    Vec3 center = 0.25f * (a + b + c + d);
    Vec3 rotated;
    Rotate(rotated, a - center, cos, sin);
    a = center + rotated;
    // The game changes the wrong corner here
    Rotate(rotated, b - center, cos, sin);
    c = center + rotated;
    Rotate(rotated, c - center, cos, sin);
    c = center + rotated;
    Rotate(rotated, d - center, cos, sin);
    d = center + rotated;
}

static inline bool IsEqual(f32 a, f32 b) { return b == a; }

void FontEffectPlayer::ApplyAppearance(f32 position, Vec3& a, Vec3& b, Vec3& c, Vec3& d, ColorInteger& color)
{
    f32 time = m_time - m_effect->m_unk8;
    f32 length = MixValues(m_effect->m_unk18, m_effect->m_unk1C, position);
    if (time < 0.0f)
        return;
    if (time > length)
        time = length;
    if (IsEqual(m_effect->m_unk34, 1.0f))
        time = length - time;
    f32 scale, alpha;
    f32 first = (0.05f * position + 0.9f) * length;
    if (time < first)
    {
        f32 rest = (first - time) / first;
        scale = 1.0f + MixValues(m_effect->m_unk28, m_effect->m_unk2C, rest * rest);
        alpha = 1.0f - rest * rest;
    }
    else
    {
        f32 part = (time - first) / (length - first);
        scale = (1.0f - part * part) * m_effect->m_unk28 + 1.0f;
        alpha = 1.0f;
    }
    Vec3 center = 0.25f * (a + b + c + d);
    a = center + scale * (a - center);
    b = center + scale * (b - center);
    c = center + scale * (c - center);
    d = center + scale * (d - center);
    color.SetHighestByte(u32(255.0f * alpha));
}

void FontEffectPlayer::ApplyHorizontalFade(Vec3& a, Vec3& b, Vec3& c, Vec3& d, Vec2& textureA, Vec2& textureB, Vec2& textureC,
                                           Vec2& textureD, const Vec2& size, ColorInteger& leftColor, ColorInteger& rightColor,
                                           const Vec3& origin)
{
    f32 left = a.m_x + origin.m_x;
    f32 right = b.m_x + origin.m_x;
    f32 start = m_effect->m_unk38.m_unk8;
    f32 end = m_effect->m_unk44.m_unk8;
    if (start + end > size.m_x)
    {
        f32 share = start / (start + end);
        start = share * size.m_x;
        end = (1.0f - share) * size.m_x;
    }
    if (right < 0.0f)
    {
        leftColor.SetAlpha(m_effect->m_unk38.m_unk0);
        rightColor.SetAlpha(m_effect->m_unk38.m_unk0);
    }
    else if (left > size.m_x)
    {
        leftColor.SetAlpha(m_effect->m_unk44.m_unk0);
        rightColor.SetAlpha(m_effect->m_unk44.m_unk0);
    }
    else if (start > 0.00001f && left < start)
    {
        if (left < 0.0f)
        {
            // What is outside isn't drawn
            leftColor.SetAlpha(m_effect->m_unk38.m_unk0);
            f32 part = -left / (b.m_x - a.m_x);
            textureA.m_x = Mix(textureA.m_x, textureB.m_x, part);
            textureD.m_x = textureA.m_x;
            a.m_x = a.m_x - left;
            d.m_x = a.m_x;
        }
        else
            leftColor.SetAlpha(Mix(m_effect->m_unk38.m_unk0, m_effect->m_unk38.m_unk4, left / start));
        if (right < start)
            rightColor.SetAlpha(Mix(m_effect->m_unk38.m_unk0, m_effect->m_unk38.m_unk4, right / start));
        else
            rightColor.SetAlpha(m_effect->m_unk38.m_unk4);
    }
    else if (end > 0.00001f && size.m_x - right < end)
    {
        if (right > size.m_x)
        {
            rightColor.SetAlpha(m_effect->m_unk44.m_unk0);
            f32 part = (right - size.m_x) / (b.m_x - a.m_x);
            textureB.m_x = textureB.m_x - part * (textureB.m_x - textureA.m_x);
            textureC.m_x = textureB.m_x;
            b.m_x = b.m_x - (right - size.m_x);
            c.m_x = b.m_x;
        }
        else
            rightColor.SetAlpha(Mix(m_effect->m_unk44.m_unk0, m_effect->m_unk44.m_unk4, (size.m_x - right) / end));
        if (size.m_x - left < end)
            leftColor.SetAlpha(Mix(m_effect->m_unk44.m_unk0, m_effect->m_unk44.m_unk4, (size.m_x - left) / end));
        else
            leftColor.SetAlpha(m_effect->m_unk44.m_unk4);
    }
    else
    {
        f32 middle = size.m_x - (start + end);
        if (middle > 0.00001f)
        {
            leftColor.SetAlpha(Mix(m_effect->m_unk38.m_unk4, m_effect->m_unk44.m_unk4, (left - start) / middle));
            rightColor.SetAlpha(Mix(m_effect->m_unk38.m_unk4, m_effect->m_unk44.m_unk4, (right - start) / middle));
        }
        else
        {
            leftColor.SetAlpha(Mix(m_effect->m_unk38.m_unk4, m_effect->m_unk44.m_unk4, 0.5f));
            rightColor.SetAlpha(Mix(m_effect->m_unk38.m_unk4, m_effect->m_unk44.m_unk4, 0.5f));
        }
    }
}

void FontEffectPlayer::ApplyVerticalFade(Vec3& a, Vec3& b, Vec3& c, Vec3& d, Vec2& textureA, Vec2& textureB, Vec2& textureC,
                                         Vec2& textureD, const Vec2& size, ColorInteger& bottomColor, ColorInteger& topColor,
                                         const Vec3& origin)
{
    f32 bottom = d.m_y + origin.m_y;
    f32 top = a.m_y + origin.m_y;
    f32 start = m_effect->m_unk50.m_unk8;
    f32 end = m_effect->m_unk5C.m_unk8;
    if (start + end > size.m_y)
    {
        f32 share = start / (start + end);
        start = share * size.m_y;
        end = (1.0f - share) * size.m_y;
    }
    if (top < 0.0f)
    {
        bottomColor.SetAlpha(m_effect->m_unk50.m_unk0);
        topColor.SetAlpha(m_effect->m_unk50.m_unk0);
    }
    else if (bottom > size.m_y)
    {
        bottomColor.SetAlpha(m_effect->m_unk5C.m_unk0);
        topColor.SetAlpha(m_effect->m_unk5C.m_unk0);
    }
    else if (start > 0.00001f && bottom < start)
    {
        if (bottom < 0.0f)
        {
            // What is outside isn't drawn
            bottomColor.SetAlpha(m_effect->m_unk50.m_unk0);
            f32 part = -bottom / (a.m_y - d.m_y);
            textureD.m_y = Mix(textureD.m_y, textureA.m_y, part);
            textureC.m_y = textureD.m_y;
            d.m_y = d.m_y - bottom;
            c.m_y = d.m_y;
        }
        else
            bottomColor.SetAlpha(Mix(m_effect->m_unk50.m_unk0, m_effect->m_unk50.m_unk4, bottom / start));
        if (top < start)
            topColor.SetAlpha(Mix(m_effect->m_unk50.m_unk0, m_effect->m_unk50.m_unk4, top / start));
        else
            topColor.SetAlpha(m_effect->m_unk50.m_unk4);
    }
    else if (end > 0.00001f && size.m_y - top < end)
    {
        if (top > size.m_y)
        {
            topColor.SetAlpha(m_effect->m_unk5C.m_unk0);
            f32 part = (top - size.m_y) / (a.m_y - d.m_y);
            textureA.m_y = textureA.m_y - part * (textureA.m_y - textureD.m_y);
            textureB.m_y = textureA.m_y;
            a.m_y = a.m_y - (top - size.m_y);
            b.m_y = a.m_y;
        }
        else
            topColor.SetAlpha(Mix(m_effect->m_unk5C.m_unk0, m_effect->m_unk5C.m_unk4, (size.m_y - top) / end));
        if (size.m_y - bottom < end)
            bottomColor.SetAlpha(Mix(m_effect->m_unk5C.m_unk0, m_effect->m_unk5C.m_unk4, (size.m_y - bottom) / end));
        else
            bottomColor.SetAlpha(m_effect->m_unk5C.m_unk4);
    }
    else
    {
        f32 middle = size.m_y - (start + end);
        if (middle > 0.00001f)
        {
            bottomColor.SetAlpha(Mix(m_effect->m_unk50.m_unk4, m_effect->m_unk5C.m_unk4, (bottom - start) / middle));
            topColor.SetAlpha(Mix(m_effect->m_unk50.m_unk4, m_effect->m_unk5C.m_unk4, (top - start) / middle));
        }
        else
        {
            bottomColor.SetAlpha(Mix(m_effect->m_unk50.m_unk4, m_effect->m_unk5C.m_unk4, 0.5f));
            topColor.SetAlpha(Mix(m_effect->m_unk50.m_unk4, m_effect->m_unk5C.m_unk4, 0.5f));
        }
    }
}

void FontEffectPlayer::Update(f32 time)
{
    if (!m_isPlaying || !m_effect)
        return;
    if (m_effect->m_unk20)
    {
        m_strength = 1.0f;
        return;
    }
    m_time += time;
    if (m_effect->m_type == FontEffect::Type_3)
    {
        f32 start = m_effect->m_unk8;
        f32 length = m_effect->m_unk1C;
        if (m_time > length + start)
            Stop();
    }
    else if (m_time < m_effect->m_unk8)
        m_strength = 0.0f;
    else if (m_time < m_effect->m_unkC)
        m_strength = (m_time - m_effect->m_unk8) / (m_effect->m_unkC - m_effect->m_unk8);
    else if (m_time < m_effect->m_unk10 || -1.0f == m_effect->m_unk10)
        m_strength = 1.0f;
    else if (m_time < m_effect->m_unk14)
        m_strength = (m_time - m_effect->m_unk14) / (m_effect->m_unk10 - m_effect->m_unk14);
    else
        Stop();
}

void FontEffectPlayer::Apply(f32 position, Vec3& a, Vec3& b, Vec3& c, Vec3& d, Vec2& textureA, Vec2& textureB, Vec2& textureC,
                             Vec2& textureD, ColorInteger& firstColor, ColorInteger& secondColor, const Vec2& size, const Vec3& origin)
{
    if (!m_effect)
        return;
    if (m_effect->m_unk20)
        position = Modulo(position + m_effect->m_unk24, 1.0f);
    switch (m_effect->m_type)
    {
    case FontEffect::Type_0:
    {
        f32 low = m_effect->m_unk28;
        f32 high = m_effect->m_unk2C;
        f32 wave = Sin(6.2831855f * (m_time * MixValues(m_effect->m_unk18, m_effect->m_unk1C, position) + position));
        f32 move = m_strength * Mix(low, high, 0.5f * (1.0f + wave));
        a.m_y += move;
        b.m_y += move;
        c.m_y += move;
        d.m_y += move;
        break;
    }
    case FontEffect::Type_1:
        ApplyScale(position, a, b, c, d);
        break;
    case FontEffect::Type_2:
        ApplyRotation(position, a, b, c, d);
        break;
    case FontEffect::Type_3:
        ApplyAppearance(position, a, b, c, d, firstColor);
        secondColor = firstColor;
        break;
    case FontEffect::Type_5:
        ApplyHorizontalFade(a, b, c, d, textureA, textureB, textureC, textureD, size, firstColor, secondColor, origin);
        break;
    case FontEffect::Type_6:
        ApplyVerticalFade(a, b, c, d, textureA, textureB, textureC, textureD, size, firstColor, secondColor, origin);
        break;
    }
}

bbool FontEffectPlayer::IsVertical() const
{
    bbool isVertical = 0;
    if (m_effect && m_effect->m_type == FontEffect::Type_6)
        isVertical = 1;
    return isVertical;
}

}  // namespace engine
