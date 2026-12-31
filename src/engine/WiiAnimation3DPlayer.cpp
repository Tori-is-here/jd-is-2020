#include "Animation3D.h"

#include "Animation3DTree.h"
#include "Memory.h"

namespace engine {

static Animation3DPlayer::Buffers* s_buffers;

Animation3DPlayer::Buffers* Animation3DPlayer::GetBuffers()
{
    if (!s_buffers)
        s_buffers = new (MemoryId_Animation) Buffers;
    return s_buffers;
}

bbool Animation3DPlayer::Update(f32 time, Vector<Matrix44>& matrices)
{
    if (!m_skeleton || !m_skeleton->IsLoaded())
        return 0;
    UpdateTime(time);
    if (m_node.IsValid())
    {
        m_move = m_offset;
        UpdateTree(time);
    }
    else
    {
        if (!m_animation || !m_animation->GetNative())
            return 0;
        UpdateTracks(NULL);
        UpdateAnimation(m_animation, m_frameTime);
    }
    if (!m_layers.size())
        return 0;
    m_skeleton->GetLocalMatrices(m_matrices);
    GetBuffers();
    m_offset = m_matrices[0];
    return 1;
}

void Animation3DPlayer::ToModel(Vector<Matrix44>& matrices)
{
    for (u32 i = 0; i < m_matrices.size(); ++i)
        matrices[i] = m_matrices[i];
}

void Animation3DPlayer::ToParent(Vector<Matrix44>& matrices)
{
    for (u32 i = 0; i < m_matrices.size(); ++i)
        m_matrices[i] = matrices[i];
}

void Animation3DPlayer::UpdateAttachments(Vector<Matrix44>& matrices) { m_skeleton->ToModel(m_matrices, matrices); }

void CreateAnimation3DBuffers() { Animation3DPlayer::GetBuffers(); }

void DestroyAnimation3DBuffers()
{
    if (s_buffers)
    {
        FreeAligned(s_buffers->m_unk0);
        s_buffers->m_unk0 = NULL;
        FreeAligned(s_buffers->m_unk4);
        s_buffers->m_unk4 = NULL;
        FreeAligned(s_buffers->m_unk8);
        s_buffers->m_unk8 = NULL;
        delete s_buffers;
        s_buffers = NULL;
    }
}

void Animation3DPlayer::ClearLayers()
{
    m_blends.clear();
    m_layers.clear();
}

f32 Animation3DPlayer::AddLayer(const Animation3DTreeResultEntry& entry)
{
    if (!entry.m_track)
        return FLT_MAX;
    const Animation3D::NativeData* animation = entry.m_track->m_definition->GetAnimation()->GetNative();
    m_layers.push_back(Layer(animation, animation->m_unkC, 0, entry.m_time, 0));
    return entry.m_weight;
}

void Animation3DPlayer::AddBlend(s16 from, s16 to, f32 weight) { m_blends.push_back(Blend(0, from, to, 0, weight, 0)); }

f32 GetInverse(f32 x) { return 1.0f / x; }

void Animation3DPlayer::SetLayers(Animation3DTreeResult& result)
{
    m_blends.clear();
    m_layers.clear();
    if (!result.m_entries.size())
        return;
    u32 capacity = result.m_entries.size() < 8 ? 8 : result.m_entries.size();
    m_blends.Reserve(capacity);
    m_layers.Reserve(capacity);
    if (result.m_entries.size() == 1)
    {
        const Animation3DTreeResultEntry& entry = result.m_entries[0];
        if (entry.m_isMoved)
            m_isMoved = 1;
        AddLayer(entry);
        return;
    }
    u32 count = result.m_entries.size();
    f32 total = 0.0f;
    for (u32 i = 0; i < count; ++i)
    {
        const Animation3DTreeResultEntry& entry = result.m_entries[i];
        if (entry.m_weight <= 0.0f)
            return;
        if (entry.m_isMoved)
            m_isMoved = 1;
        total += entry.m_weight;
    }
    f32 scale = GetInverse(total);
    f32 sum = scale * AddLayer(result.m_entries[0]);
    f32 weight = scale * AddLayer(result.m_entries[1]);
    if (sum == FLT_MAX || weight == FLT_MAX)
    {
        ClearLayers();
        return;
    }
    AddBlend(Blend::FromLayer(0), Blend::FromLayer(1), weight / (sum + weight));
    sum += weight;
    u16 i;
    u16 last = 0;
    for (i = 2; i < count; ++last, ++i)
    {
        weight = scale * AddLayer(result.m_entries[i]);
        if (weight == FLT_MAX)
        {
            ClearLayers();
            return;
        }
        AddBlend(Blend::FromBlend(last), Blend::FromLayer(i), weight / (sum + weight));
        sum += weight;
    }
}

void Animation3DPlayer::SetLayer(const Animation3D* animation, f32 time)
{
    m_blends.clear();
    m_layers.clear();
    m_blends.Reserve(8);
    m_layers.Reserve(8);
    m_layers.push_back(Layer(animation->GetNative(), animation->GetNative()->m_unkC, 0, time, 0));
}

void Animation3DPlayer::ClearLastLayers()
{
    m_lastBlends.clear();
    m_lastLayers.clear();
    m_lastWeight = -1.0f;
}

void Animation3DPlayer::KeepLayers()
{
    m_lastBlends.clear();
    m_lastBlends.Reserve(m_blends.size());
    m_lastLayers.clear();
    m_lastLayers.Reserve(m_layers.size());
    for (u32 i = 0; i < m_layers.size(); ++i)
    {
        const Layer& x = m_layers[i];
        m_lastLayers.push_back(Layer(x.m_animation, x.m_unk4, x.m_unk6, x.m_time, x.m_unkC));
    }
    for (u32 i = 0; i < m_blends.size(); ++i)
    {
        const Blend& x = m_blends[i];
        m_lastBlends.push_back(Blend(x.m_unk0, x.m_from, x.m_to, x.m_unk6, x.m_weight, x.m_unkC));
    }
}

void Animation3DPlayer::BlendLastLayers()
{
    if (!m_lastLayers.size())
        return;
    u32 i;
    u16 layers = m_layers.size();
    u16 blends = m_blends.size();
    for (i = 0; i < m_lastLayers.size(); ++i)
    {
        const Layer& x = m_lastLayers[i];
        m_layers.push_back(Layer(x.m_animation, x.m_unk4, x.m_unk6, x.m_time, x.m_unkC));
    }
    for (i = 0; i < m_lastBlends.size(); ++i)
    {
        const Blend& x = m_lastBlends[i];
        u16 from = Blend::Move(x.m_from, layers, blends);
        u16 to = Blend::Move(x.m_to, layers, blends);
        m_blends.push_back(Blend(x.m_unk0, from, to, x.m_unk6, x.m_weight, x.m_unkC));
    }
    u16 from = blends ? Blend::FromBlend(blends - 1) : Blend::FromLayer(0);
    u16 to = m_lastBlends.size() ? Blend::FromBlend(m_blends.size() - 1) : Blend::FromLayer(layers);
    m_blends.push_back(Blend(0, from, to, 0, m_lastWeight, 0));
}

}  // namespace engine
