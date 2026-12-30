#ifndef ENGINE_ANIMATION_H
#define ENGINE_ANIMATION_H

#include "Aabb.h"
#include "GameEvent.h"
#include "Path.h"
#include "SmallVector.h"
#include "StringId.h"
#include "Vector.h"

namespace engine {

class Pickable;
class Serializer;
class Material;

// Says that the animation got to a marker
class AnimMarkerEvent : public GameEvent {
public:
    static const u32 c_id = 0x2CF531DD;

    virtual u32 GetClassId() const { return c_id; }

    u32 m_bone;  // or -1 for the first one
    StringId m_name;
    Vec2 m_localPosition;
    Vec2 m_position;
};

// Says that a polyline of the animation got to a marker
class AnimPolylineEvent : public AnimMarkerEvent {
public:
    static const u32 c_id = 0xF366A28D;

    StringId GetPolyline() const { return m_polyline; }
    void SetPoints(const Vec2* points, u32 count);

private:
    u32 m_unk28;
    StringId m_polyline;
    const Vec2* m_points;
    u32 m_count;
};

// Says that an actor's animation was updated
class EventAnimUpdated : public GameEvent {
public:
    static const u32 c_id = 0x85E40D29;

    EventAnimUpdated(f32 time) : m_time(time) {}

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

private:
    f32 m_time;
};

// Says which animation ends
class EventAnimChanged : public GameEvent {
public:
    static const u32 c_id = 0x091EBDD8;

    EventAnimChanged(StringId name) : m_name(name) {}

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

private:
    StringId m_name;
};

// Which parts of the picture are shown
typedef SmallVector<char, 1, 5> PatchList;

// The animation that a mesh shows, and at which time
struct AnimationState {
    AnimationState() : m_track(-1), m_time(0.0f), m_weight(1.0f), m_unkC(1) {}

    s32 m_track;
    f32 m_time;  // in frames
    f32 m_weight;
    s32 m_unkC;
    PatchList m_patches;
};

// Points that are moved by the bones
struct Polyline {
    Vector<Vec2> m_points;
};

// Values that are found by their names
template <class T>
struct NamedValues {
    // -1 if there is none
    s32 FindIndex(const StringId& name) { return m_names.Find(name); }

    SmallVector<StringId, 1, 5> m_names;
    Vector<T> m_values;
};

class Skeleton {
public:
    enum BoneFlag {
        BoneFlag_Unk8 = 0x8
    };

    struct BoneInfo {
        u32 m_unk0;
        u8 m_flags;
        u8 m_unk5[0x1F];
    };

    s32 FindBone(const StringId& name) const;
    u32 GetRootBone() const;
    bbool FindPolyline(StringId name, Polyline*& polyline);

    // Moves the bones and what they move
    void Move(void* bones, const Vec3& move, void* unk, bbool bonesOnly);

    bbool IsBoneVisible(u32 i) { return m_bones[i].m_flags & BoneFlag_Unk8; }

    u8 m_unk0[0x10];
    Vector<BoneInfo> m_bones;
    u8 m_unk1C[0xC];
    Vector<PatchList> m_patchLists;
    u8 m_unk34[0x68];
    NamedValues<s32> m_patchNames;
};

// What an animation file has
struct AnimationResource {
    u8 m_unk0[0x10];
    Aabb m_bounds;
    Aabb m_patchBounds;
};

// The pictures for the textures of a material
struct TexturePaths {
    PathPointer m_textures[8];
    PathPointer m_unk20;
};

// The animations and pictures that something was made of
class AnimationBank {
public:
    Skeleton* GetSkeleton() const;
    AnimationResource* FindAnimation(const StringId& name);
    bbool HasUnk2142AC();
    bbool HasPatchBounds();

private:
    struct TextureEntry {
        StringId m_name;
        Path m_path;
        TexturePaths m_texturePaths;
        Path m_unk40;
    };
    struct Unk24 {
        u32 m_unk0;
        Path m_path;
        u8 m_unk1C[0x10];
    };

    Path m_path;
    Vector<TextureEntry> m_textures;
    Vector<Unk24> m_unk24;
    u8 m_unk30[0x10];
    NamedValues<u32> m_unk40;

public:
    Aabb m_bounds;
};

// An animation as it is described in the template
struct AnimationDefinition {
    f32 GetStart() const { return m_start; }
    f32 GetEnd() const { return m_end; }

    ~AnimationDefinition();

    AnimationResource* GetResource() const;

    Path m_path;
    StringId m_name;
    u8 m_unk1C[0x10];
    f32 m_shadowScale;
    u8 m_unk30[8];
    bbool m_unk38;
    bbool m_reversed;
    bbool m_unk40;
    u8 m_unk44[0x14];
    f32 m_start;
    f32 m_end;
};

struct AnimationTrack {
    AnimationDefinition* m_definition;
};

struct AnimationIndex {
    ~AnimationIndex() {}

    u32 m_value;
};

// The animations that a template has
class AnimationSet_Template {
public:
    AnimationSet_Template();
    static const char* GetTypeName();
    void Serialize(Serializer& serializer, u32 flags);
    void Load(void* unk);
    void Unload();

private:
    struct Unk0C {
        u32 m_unk0;
        Vector<AnimationIndex> m_unk4;
        NamedValues<AnimationIndex> m_unk10;
    };

    Vector<AnimationDefinition> m_definitions;
    Vector<Unk0C> m_unk0C;

public:
    AnimationBank m_bank;

private:
    NamedValues<u32> m_unk88;
    NamedValues<u32> m_unkA8;
    u32 m_unkC8;
};

// The animations that one actor has
class AnimationSet {
public:
    struct TextureEntry {
        StringId m_name;
        Material* m_material;
    };

    AnimationSet();
    ~AnimationSet();

    static const char* GetTypeName();
    void Serialize(Serializer& serializer, u32 flags);
    void SetTemplate(const AnimationSet_Template* x);
    void SetResources(void* resources);
    void Load();
    void Unload();
    bbool Load(const String8& name, void* resources, void* unk);
    bbool IsLoaded() const;
    void SetTime(f32 x);
    void SetPath(const Path& x);
    bbool CheckAnimations(String8* missing);
    bbool CheckTextures(String8* missing);
    bbool Link();
    s32 FindTrack(const StringId& name);
    AnimationTrack* GetNamedTrack(const StringId& name);

    Skeleton* GetSkeleton() const
    {
        const AnimationBank& bank = m_bank;
        Skeleton* skeleton = bank.GetSkeleton();
        return skeleton ? skeleton : m_template->m_bank.GetSkeleton();
    }
    AnimationResource* FindAnimation(const StringId& name)
    {
        AnimationResource* animation = m_bank.FindAnimation(name);
        return animation ? animation : m_template->m_bank.FindAnimation(name);
    }
    bbool HasUnk2142AC()
    {
        bbool result = 1;
        if (m_bank.HasUnk2142AC() == 0 && m_template->m_bank.HasUnk2142AC() == 0)
            result = 0;
        return result;
    }
    bbool HasPatchBounds()
    {
        bbool result = 1;
        if (!m_bank.HasPatchBounds() && !m_template->m_bank.HasPatchBounds())
            result = 0;
        return result;
    }
    Aabb GetBounds() const
    {
        Aabb bounds(Vec2::c_zero, Vec2::c_zero);
        bounds = m_bank.m_bounds;
        const Aabb& other = m_template->m_bank.m_bounds;
        if (other.IsValid())
            bounds.Grow(other);
        return bounds;
    }

    u32 GetTrackCount() const { return m_tracks.size(); }
    AnimationTrack* GetTrack(s32 i) const { return i < s32(m_tracks.size()) ? m_tracks[i] : NULL; }
    Vector<TextureEntry>& GetTextures() { return m_textures; }

private:
    u8 m_unk0[0xC];
    AnimationBank m_bank;
    u8 m_unk7C[0x34];
    AnimationSet_Template* m_template;
    Vector<AnimationTrack*> m_tracks;
    u8 m_unkC0[0x28];
    Vector<TextureEntry> m_textures;
    u8 m_unkF4[0x18];
    f32 m_time;
    bbool m_isLoaded;
    bbool m_isLinked;
    u32 m_unk118;
};

typedef SmallVector<AnimMarkerEvent*, 1, 5> AnimationEvents;

// An animation that is running
class PlayedAnimation {
public:
    PlayedAnimation() : m_set(NULL), m_track(-1), m_position(0.0f), m_speed(1.0f), m_time(0.0f), m_isControlled(0), m_isLooped(0), m_isReversed(0) {}
    PlayedAnimation(AnimationSet* set)
        : m_set(set), m_track(-1), m_position(0.0f), m_speed(1.0f), m_time(0.0f), m_isControlled(0), m_isLooped(0), m_isReversed(0)
    {
    }

    static const char* GetTypeName();
    void Serialize(Serializer& serializer, u32 flags);

    AnimationTrack* GetTrack() const;
    void SetTrack(s32 track, f32 position);
    void Update(f32 time, AnimationEvents& events);
    void SetTime(f32 time, AnimationEvents* events);
    void Restart(f32 position);
    void GoToStart();
    bbool IsFinished() const;

    void SetSet(AnimationSet* x) { m_set = x; }
    void SetSpeed(f32 x) { m_speed = x; }
    void SetLooped(bbool x) { m_isLooped = x; }
    bbool IsLooped() const { return m_isLooped; }
    s32 GetTrackIndex() const { return m_track; }
    f32 GetTime() const { return m_time; }

private:
    AnimationSet* m_set;
    s32 m_track;
    f32 m_position;
    f32 m_speed;
    f32 m_time;
    bbool m_isControlled;
    bbool m_isLooped;
    bbool m_isReversed;
};

}  // namespace engine

#endif  // ENGINE_ANIMATION_H
