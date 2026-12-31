#pragma inline_depth(7)
#include "ResourceTypes.h"

#include "Actor.h"
#include "AnimEvents.h"
#include "Animation3D.h"
#include "AnimationFile.h"
#include "ArchiveVector.h"
#include "Engine.h"
#include "File.h"

namespace engine {

bbool SerializeVersion(Archive& archive, u32 version);

inline void Animation3D::Track::Serialize(Archive& archive)
{
    m_name.Serialize(archive);
    archive.Serialize(reinterpret_cast<u32&>(m_type));
    archive.Serialize(reinterpret_cast<u32&>(m_event));
    u32 count;
    if (archive.IsReading())
    {
        archive.Serialize(count);
        m_keys.resize(count);
    }
    else
    {
        count = m_keys.size();
        archive.Serialize(count);
    }
    for (u32 i = 0; i < count; ++i)
    {
        archive.Serialize(reinterpret_cast<u32&>(m_keys[i].m_frame));
        archive.Serialize(reinterpret_cast<u32&>(m_keys[i].m_isInterpolated));
        archive.Serialize(reinterpret_cast<u32&>(m_keys[i].m_value));
    }
}

Animation3DResource::Animation3DResource(const Path& path) : Resource(path), m_unk54(0), m_data(NULL)
{
    m_unk5C = 1;
}

Animation3DResource::~Animation3DResource() { UnloadData(); }

void Animation3DResource::UnloadData()
{
    if (m_data)
    {
        delete m_data;
        m_data = NULL;
    }
    m_data = NULL;
}

bbool Animation3DResource::Load() { return Load(const_cast<u32&>(GetFiles()->GetPlatform())); }

bbool Animation3DResource::Load(u32& platform)
{
    Load(GetPath(), platform, 0, 1);
    OnLoaded(GetPath(), platform, 0);
    return 1;
}

bbool Animation3DResource::Load(const Path& path, u32& platform, bbool unk1, bbool unk2)
{
    Path cookedPath = GetFiles()->Resolve(path, platform, 1);
    m_data = new (MemoryId_Animation) Animation3D;
    if (!m_data->Load(cookedPath, 1, !(c_platformWii - platform)))
        return 0;
    OnLoaded(path, platform, unk1);
    return 1;
}

void Animation3DResource::OnLoaded(const Path& path, u32& platform, bbool unk) {}

Animation3D::Animation3D() : m_nativeSize(0), m_native(NULL)
{
    m_frameRate = 60;
    m_frameCount = 0;
    m_firstFrame = 0;
    m_unk4 = 0;
}

Animation3D::~Animation3D()
{
    if (m_native)
        FreeAligned(m_native);
}

bbool Animation3D::Load(const Path& path, bbool exists, bbool isNative)
{
    if (!exists && !GetFileServer()->Exists(path))
        return 0;
    BaseFile* file = GetFileServer()->Open(path, FileMode_Read);
    if (file)
    {
        if (!static_cast<u32>(file->GetSize()))
        {
            GetFileServer()->Close(file);
            return 0;
        }
        u32 size = file->GetSize();
        Archive archive(size, size, 1);
        file->Read(archive.GetData(), size);
        archive.StartReading();
        GetFileServer()->Close(file);
        archive.CreatePointerTable();
        Serialize(archive, isNative);
        return 1;
    }
    return 0;
}

#pragma inline_depth(6)
void Animation3D::Serialize(Archive& archive, bbool isNative)
{
    SerializeVersion(archive, 7);
    archive.AddPointer(this);
    m_name.Serialize(archive);
    archive.Serialize(m_unk4);
    archive.Serialize(reinterpret_cast<u32&>(m_frameRate));
    archive.Serialize(m_firstFrame);
    archive.Serialize(reinterpret_cast<u32&>(m_frameCount));
    engine::Serialize(m_nodes, archive);
    engine::Serialize(m_tracks, archive);
    archive.SerializeBytes(m_nativeSize);
    if (m_nativeSize)
    {
        if (archive.IsReading())
            m_native = static_cast<NativeData*>(AllocateAligned(m_nativeSize, 16));
        archive.SerializeBytes(m_native, m_nativeSize);
    }
}
#pragma inline_depth(7)

s32 Animation3D::GetNodeCount() const
{
    s32 count = m_nodes.size();
    if (m_native && m_native->m_nodeCount > count)
        return m_native->m_nodeCount;
    return count;
}

bbool Animation3D::FindTrack(const StringId& name, s32& index) const
{
    for (index = 0; index < s32(m_tracks.size()); ++index)
    {
        if (name == m_tracks[index].m_name)
            return 1;
    }
    return 0;
}

void Animation3D::UpdateTracks(Vector<TrackState>& states, u32 frame) const
{
    states.resize(m_tracks.size());
    for (u32 i = 0; i < m_tracks.size(); ++i)
    {
        const Track& track = m_tracks[i];
        const Key* next = NULL;
        if (!track.m_keys.size())
            continue;
        states[i].m_key = 0;
        const Key* key = &track.m_keys[0];
        while (key)
        {
            if (states[i].m_key < s32(track.m_keys.size() - 1))
            {
                s32 index = states[i].m_key + 1;
                next = &track.m_keys[index];
                if (frame >= next->m_frame)
                {
                    states[i].m_key = index;
                    key = next;
                    continue;
                }
            }
            if (!next || !key->m_isInterpolated || track.m_type == ValueType_Bool)
                states[i].m_value = key->m_value;
            else if (key->m_frame != next->m_frame)
            {
                f32 ratio = (f32(frame) - f32(key->m_frame)) / f32(next->m_frame - key->m_frame);
                if (track.m_type == ValueType_Float)
                    states[i].m_floatValue = key->m_floatValue + ratio * (next->m_floatValue - key->m_floatValue);
                else
                    states[i].m_value = key->m_value + s32(ratio * f32(next->m_value - key->m_value));
            }
            key = NULL;
        }
    }
}

void Animation3D::SendEvent(Actor* actor, Track& track)
{
    switch (track.m_event)
    {
    case 0:
    case 1:
    {
        AnimGameplayEvent event;
        event.m_unk4 = reinterpret_cast<const u32&>(actor->GetHandle());
        event.m_name = track.m_name;
        actor->Send(&event);
        break;
    }
    case 2:
    {
        AnimFXEvent event;
        event.m_unk4 = reinterpret_cast<const u32&>(actor->GetHandle());
        event.m_name = track.m_name;
        actor->Send(&event);
        break;
    }
    case 3:
    {
        AnimAnimationEvent event;
        event.m_unk4 = reinterpret_cast<const u32&>(actor->GetHandle());
        event.m_name = track.m_name;
        actor->Send(&event);
        break;
    }
    }
}

void Animation3D::SendEvents(Actor* actor, const Vector<TrackState>* states, const Vector<TrackState>* last)
{
    if (states && states->size() == m_tracks.size())
    {
        if (!last || last->size() != states->size())
        {
            for (u32 i = 0; i < m_tracks.size(); ++i)
            {
                Track& track = m_tracks[i];
                if (track.m_type == ValueType_Bool && (*states)[i].m_value)
                    SendEvent(actor, track);
            }
        }
        else
        {
            for (u32 i = 0; i < m_tracks.size(); ++i)
            {
                Track& track = m_tracks[i];
                if (track.m_type == ValueType_Bool)
                {
                    const TrackState& state = (*states)[i];
                    const TrackState& lastState = (*last)[i];
                    if (state.m_value && !lastState.m_value)
                        SendEvent(actor, track);
                }
            }
        }
    }
}

}  // namespace engine
