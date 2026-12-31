#include "Animation3D.h"

#include "Actor.h"
#include "Animation3DTree.h"
#include "FloatMath.h"

namespace engine {

Animation3DPlayer::Animation3DPlayer()
{
    m_skeleton = NULL;
    m_animation = NULL;
    m_time = 0.0f;
    m_frameTime = 0.0f;
    m_frame = 0;
    m_isFrameFixed = 0;
    m_position.m_x = 0.0f;
    m_position.m_y = 0.0f;
    m_position.m_z = 0.0f;
    m_mode = Mode_Cine;
    m_isMoved = 0;
    m_move.SetIdentity();
    m_offset.SetIdentity();
    m_set = NULL;
    m_list = NULL;
    m_tree = NULL;
    m_inputs = NULL;
    m_lastWeight = -1.0f;
    m_blendSpeed = 1.0f;
    m_blendTime = 0.0f;
}

void Animation3DPlayer::SetSkeleton(Skeleton3D* x)
{
    m_skeleton = x;
    if (!x)
    {
        m_matrices.clear();
        return;
    }
    m_matrices.resize(x->GetMatrixCount());
    m_time = 0.0f;
}

void Animation3DPlayer::SetAnimation(Animation3D* x, const Vec3* position, f32 time)
{
    if (m_animation == x)
        return;
    m_animation = x;
    if (position)
        m_position = *position;
    m_time = 0.0f;
    m_trackStates.clear();
    ClearLayers();
    ClearLastLayers();
    if (!m_animation)
        return;
    if (0.0f != time)
    {
        f32 frameRate = f32(m_animation->GetFrameRate());
        m_time = time * f32(m_animation->GetLength()) / frameRate;
    }
    s32 count = m_animation->GetNodeCount();
    if (count > s32(m_matrices.size()))
        m_matrices.resize(count);
    s32 trackCount = m_animation->GetTracks().size();
    if (!trackCount)
        return;
    m_trackStates.resize(trackCount);
    for (u32 i = 0; i < m_trackStates.size(); ++i)
    {
        m_trackStates[i].m_key = 0;
        m_trackStates[i].m_value = m_animation->GetTracks()[i].m_keys[0].m_value;
    }
}

void Animation3DPlayer::SetNode(StringId name)
{
    if (m_tree && m_inputs)
    {
        if (name.IsValid() && m_tree->HasNode(name))
        {
            m_node = name;
            m_tree->SetNode(m_node);
            return;
        }
        m_tree->SetRestart(1);
        m_tree->SetSkipTransition(1);
    }
    m_node.Clear();
    ClearLayers();
    ClearLastLayers();
}

bbool Animation3DPlayer::IsActive() const
{
    if (!m_skeleton)
        return 0;
    if (m_node.IsValid())
        return 1;
    return m_animation != NULL;
}

void Animation3DPlayer::UpdateTime(f32 time)
{
    m_isMoved = 0;
    if (!m_animation)
    {
        m_time += time;
        return;
    }
    if (m_isFrameFixed)
    {
        m_time = f32(m_frame) / f32(m_animation->GetFrameRate());
        m_frameTime = m_time;
        return;
    }
    m_time += time;
    m_frame = s32(m_time * f32(m_animation->GetFrameRate()));
    if (m_frame > m_animation->GetFrameCount())
    {
        m_frame -= m_animation->GetFrameCount();
        m_time -= f32(m_animation->GetFrameCount()) / f32(m_animation->GetFrameRate());
        m_isMoved = 1;
        m_move = m_offset;
    }
    m_frameTime = f32(m_frame) / f32(m_animation->GetFrameRate());
}

void Animation3DPlayer::UpdateTree(f32 time)
{
    m_tree->Update(m_blendTime + time, *m_inputs);
    m_blendTime = 0.0f;
    if (m_tree->GetBlend() != -1)
    {
        u32 frames = m_tree->GetBlendFrames();
        if (frames)
        {
            m_lastWeight = 1.0f;
            m_blendSpeed = 60.0f / f32(frames);
            KeepLayers();
        }
        else
            m_lastWeight = -1.0f;
    }
    else if (m_lastWeight > 0.0f)
    {
        m_lastWeight -= time * m_blendSpeed;
        if (m_lastWeight < 0.0f)
        {
            m_blendTime = 1.0f / m_blendSpeed;
            m_lastWeight = -1.0f;
            m_tree->EndTransition(1);
        }
    }
    UpdateTracks(&m_tree->GetResult());
    SetLayers(const_cast<Animation3DTreeResult&>(m_tree->GetResult()));
    if (m_lastWeight > 0.0f)
        BlendLastLayers();
}

void Animation3DPlayer::UpdateAnimation(const Animation3D* animation, f32 time) { SetLayer(animation, time); }

void Animation3DPlayer::SendEvents(Actor* actor)
{
    u32 count = m_tree->GetResult().m_entries.size();
    for (u32 i = 0; i < count; ++i)
    {
        const Animation3DTreeResultEntry& entry = m_tree->GetResult().m_entries[i];
        if (entry.m_track)
        {
            Animation3D* animation = entry.m_track->m_definition->GetAnimation();
            if (animation)
                animation->SendEvents(actor, &entry.m_states, entry.m_last);
        }
    }
}

bbool Animation3DPlayer::UpdateTracks(const Animation3DTreeResult* result)
{
    if (!m_animation)
        return 0;
    if (m_animation->GetTracks().size() != m_trackStates.size())
        return 0;
    for (u32 i = 0; i < m_trackStates.size(); ++i)
    {
        const Animation3D::Track& track = m_animation->GetTracks()[i];
        const Animation3D::Key* key;
        const Animation3D::Key* next = NULL;
        if (!track.m_keys.size())
            continue;
        if (m_trackStates[i].m_key >= s32(track.m_keys.size()))
        {
            m_trackStates[i].m_key = 0;
            key = &track.m_keys[0];
        }
        else
        {
            key = &track.m_keys[m_trackStates[i].m_key];
            if (key->m_frame > m_frame)
            {
                m_trackStates[i].m_key = 0;
                key = &track.m_keys[0];
            }
        }
        while (key)
        {
            if (m_trackStates[i].m_key < s32(track.m_keys.size() - 1))
            {
                s32 index = m_trackStates[i].m_key + 1;
                next = &track.m_keys[index];
                if (m_frame >= next->m_frame)
                {
                    ++m_trackStates[i].m_key;
                    key = next;
                    continue;
                }
            }
            if (!next || !key->m_isInterpolated || track.m_type == Animation3D::ValueType_Bool)
                m_trackStates[i].m_value = key->m_value;
            else if (key->m_frame != next->m_frame)
            {
                f32 ratio = (f32(m_frame) - f32(key->m_frame)) / f32(next->m_frame - key->m_frame);
                if (track.m_type == Animation3D::ValueType_Float)
                    m_trackStates[i].m_floatValue = key->m_floatValue + ratio * (next->m_floatValue - key->m_floatValue);
                else
                    m_trackStates[i].m_value = key->m_value + s32(ratio * f32(next->m_value - key->m_value));
            }
            key = NULL;
        }
    }
    return 1;
}

}  // namespace engine
