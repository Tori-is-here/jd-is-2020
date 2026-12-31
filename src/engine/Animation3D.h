#ifndef ENGINE_ANIMATION_3D_H
#define ENGINE_ANIMATION_3D_H

#include "Aabb.h"
#include "Matrix44.h"
#include "Mesh.h"
#include "ModelData.h"
#include "Path.h"
#include "StringId.h"
#include "TextureReference.h"
#include "Vector.h"

namespace engine {

class Actor;
class ActorInput;
class Animation3DTree;
class Animation3DTreeResult;
struct Animation3DTreeResultEntry;
class Archive;
class ResourceSet;
class Serializer;

// The nodes of a model
class Skeleton3D {
public:
    struct Node {
        void Serialize(Archive& archive);

        StringId m_name;
        s32 m_parent;  // -1 if there is none
        Matrix44 m_matrix;
        mutable bbool m_isDone;
    };

    // Nodes that belong together
    struct Group {
        void Serialize(Archive& archive);

        StringId m_name;
        Vector<u32> m_nodes;
    };

    Skeleton3D();
    ~Skeleton3D();

    bbool Load(const Path& path, bbool exists, bbool isNative);
    void Serialize(Archive& archive, bbool isNative);
    // From the space of their parents
    void GetLocalMatrices(Vector<Matrix44>& matrices) const;
    // Where the nodes are without an animation
    void GetMatrices(Vector<Matrix44>& matrices) const;
    void ToModel(const Vector<Matrix44>& local, Vector<Matrix44>& matrices) const;
    s32 GetMatrixCount() const;
    // -1 if there is none
    u32 FindNode(StringId name) const;

    u32 GetNodeCount() const { return m_nodes.size(); }
    const Node& GetNode(s32 i) const { return m_nodes.GetAt(i); }
    bbool IsLoaded() const { return m_native != NULL; }

private:
    // What the console draws
    struct NativeData {
        u8 m_unk0[0x10];
        u16 m_nodeCount;
    };

    void GetMatrix(s32 i, Vector<Matrix44>& matrices) const;
    void ToModel(s32 i, const Vector<Matrix44>& local, Vector<Matrix44>& matrices) const;

    Vector<Node> m_nodes;
    Vector<Group> m_groups;
    u32 m_nativeSize;
    NativeData* m_native;
};

// How the nodes move
class Animation3D {
public:
    // A value that changes, but isn't the matrix of a node
    struct Key {
        s32 m_frame;
        bbool m_isInterpolated;
        union {
            s32 m_value;
            f32 m_floatValue;
        };
    };

    enum ValueType {
        ValueType_Integer,
        ValueType_Bool,
        ValueType_Float
    };

    struct Track {
        void Serialize(Archive& archive);

        s32 m_type;  // a ValueType
        StringId m_name;
        s32 m_event;  // which one is sent when a bool gets true
        Vector<Key> m_keys;
    };

    struct NodeName {
        void Serialize(Archive& archive) { m_name.Serialize(archive); }

        StringId m_name;
    };

    // Where a track is
    struct TrackState {
        s32 m_key;
        u32 m_unk4;
        union {
            s32 m_value;
            f32 m_floatValue;
        };
    };

    Animation3D();
    ~Animation3D();

    bbool Load(const Path& path, bbool exists, bbool isNative);
    void Serialize(Archive& archive, bbool isNative);
    s32 GetNodeCount() const;
    // Whether there is a track with this name
    bbool FindTrack(const StringId& name, s32& index) const;
    void UpdateTracks(Vector<TrackState>& states, u32 frame) const;
    // If a track got true
    void SendEvents(Actor* actor, const Vector<TrackState>* states, const Vector<TrackState>* last);

    s32 GetFrameRate() const { return m_frameRate; }
    s32 GetFrameCount() const { return m_frameCount; }
    u32 GetLength() const { return m_frameCount - m_firstFrame; }
    const Vector<Track>& GetTracks() const { return m_tracks; }

    // What the console draws
    struct NativeData {
        u8 m_unk0[0xC];
        u16 m_unkC;
        u16 m_nodeCount;
    };

    const NativeData* GetNative() const { return m_native; }

private:
    void SendEvent(Actor* actor, Track& track);

    StringId m_name;
    u32 m_unk4;
    s32 m_frameRate;
    u32 m_firstFrame;
    s32 m_frameCount;
    Vector<NodeName> m_nodes;
    Vector<Track> m_tracks;
    u32 m_nativeSize;
    NativeData* m_native;
};

// An animation that can be found by its name
class Animation3DDescription {
public:
    static const char* GetTypeName() { return GetName(); }
    static const char* GetName() NEVER_INLINE { return NULL; }

    Animation3DDescription()
        : m_speed(1.0f), m_unk20(1.0f), m_isLooped(0), m_isReversed(0), m_unk2C(0), m_unk30(0), m_unk34(1), m_start(0.0f), m_end(0.0f)
    {
    }

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);
    // Returns whether the file is there. The text isn't used
    bbool Load(String8& missing);
    Animation3D* GetAnimation() const;
    f32 GetFrameRate() const;
    bbool IsControlled() const { return m_unk2C || m_unk30; }

    Path m_path;
    StringId m_name;
    f32 m_speed;
    f32 m_unk20;
    bbool m_isLooped;
    bbool m_isReversed;
    bbool m_unk2C;
    bbool m_unk30;
    bbool m_unk34;
    TextureReference m_animation;
    f32 m_start;  // in seconds
    f32 m_end;
};

// An animation that an actor can play
struct Animation3DTrack {
    Animation3DTrack() : m_definition(NULL), m_unk4(0.0f) {}

    Animation3DDescription* m_definition;
    f32 m_unk4;
};

// The animations that the file of an actor lists
class Animation3DSet_Template {
public:
    Animation3DSet_Template() : m_isLoaded(0) {}

    static const char* GetTypeName();

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);
    void Load(ResourceSet* resources);
    bbool IsLoaded() const { return m_isLoaded; }

    Vector<Animation3DDescription> m_animations;
    bbool m_isLoaded;
};

// Those, and the ones of one actor
class Animation3DSet {
public:
    Animation3DSet();
    ~Animation3DSet();

    static const char* GetTypeName();

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);
    void Init(const Animation3DSet_Template* x);
    void Clear();
    void AddOwn();
    void AddTrack(Animation3DTrack* x);
    bbool UpdateLoaded();
    bbool IsLoaded() const;
    // NULL if there is none
    Animation3DTrack* GetTrack(s32 i) const;
    // -1 if there is none
    s32 FindTrack(const StringId& name) const;

private:
    Animation3DSet_Template* m_template;
    Vector<Animation3DDescription> m_own;
    Vector<Animation3DTrack*> m_tracks;
};

// An animation that is running
class PlayedAnimation3D {
public:
    explicit PlayedAnimation3D(Animation3DSet* set);

    void SetTrack(s32 track);
    Animation3DTrack* GetTrack() const;
    bbool IsFinished() const;
    void GoToStart();
    // The end, if it is played backwards
    f32 GetStart() const;
    void Update(f32 time);
    void SetTime(f32 time);
    // From 0 to 1
    f32 GetPosition() const;
    void UpdateStates(Vector<Animation3D::TrackState>& states);
    void Free();

    bbool HasSet() const { return m_set != NULL; }
    void SetSet(Animation3DSet* x) { m_set = x; }
    f32 GetSpeed() const { return m_speed; }
    void SetSpeed(f32 x) { m_speed = x; }
    f32 GetTime() const { return m_time; }
    // If something else moves it
    f32 GetControlledPosition() const { return m_position; }
    void SetControlledPosition(f32 x) { m_position = x; }
    void SetControlled(bbool x) { m_isControlled = x; }
    bbool IsLooped() const { return m_isLooped; }
    bbool GetUnk20() const { return m_unk20; }
    const Vector<Animation3D::TrackState>* GetLastStates() const { return &m_last; }

private:
    Animation3DSet* m_set;
    s32 m_track;
    f32 m_speed;
    f32 m_time;
    f32 m_position;       // if something else moves it
    bbool m_isControlled;
    bbool m_isLooped;
    bbool m_isReversed;
    bbool m_unk20;
    Vector<Animation3D::TrackState> m_states;
    Vector<Animation3D::TrackState> m_last;  // from the frame before
};

// The files of animations
class Animation3DList : public Vector<TextureReference> {
public:
    void Reserve(u32 count);
    void Add(const TextureReference& x);
    bbool Contains(const TextureReference& x) const;
};

// Moves the nodes of a model
class Animation3DPlayer {
public:
    // What a movement of the first node does
    enum Mode {
        Mode_Cine,               // it moves the picture
        Mode_Contracted,         // nothing
        Mode_Expanded,           // it stays where it is after the animation
        Mode_ExpandedAffectPos   // the actor moves with it
    };

    Animation3DPlayer();

    void SetSkeleton(Skeleton3D* x);
    void SetAnimation(Animation3D* x, const Vec3* position, f32 time);
    void SetNode(StringId name);
    bbool IsActive() const;
    // Returns whether the matrices were set
    bbool Update(f32 time, Vector<Matrix44>& matrices);
    // From the space of the parent of a node, and back to it
    void ToModel(Vector<Matrix44>& matrices);
    void ToParent(Vector<Matrix44>& matrices);
    void UpdateAttachments(Vector<Matrix44>& matrices);
    void SendEvents(Actor* actor);

    s32& GetMode() { return m_mode; }
    Skeleton3D* GetSkeleton() const { return m_skeleton; }
    bbool IsVisible(s32 track) const
    {
        if (track < 0 || track >= s32(m_trackStates.size()))
            return 0;
        return m_trackStates[track].m_value;
    }
    void SetSources(Animation3DList* list, Animation3DSet* set, Animation3DTree* tree, Vector<ActorInput>* inputs)
    {
        m_tree = tree;
        m_list = list;
        m_set = set;
        m_inputs = inputs;
    }

    // The memory that all players use to move nodes
    struct Buffers {
        ~Buffers() {}

        void* m_unk0;
        void* m_unk4;
        void* m_unk8;
    };

    static Buffers* GetBuffers();

    s32 m_mode;  // a Mode
    bbool m_isMoved;
    Matrix44 m_move;    // since the last frame
    Matrix44 m_offset;  // of the first node

private:
    // An animation that a part of the nodes' movement comes from
    struct Layer {
        Layer(const Animation3D::NativeData* animation, u16 unk4, u16 unk6, f32 time, u32 unkC)
            : m_animation(animation), m_unk4(unk4), m_unk6(unk6), m_time(time), m_unkC(unkC)
        {
        }

        const Animation3D::NativeData* m_animation;
        u16 m_unk4;
        u16 m_unk6;
        f32 m_time;
        u32 m_unkC;
    };

    // Mixes two layers, or the results of earlier ones
    struct Blend {
        enum {
            Source_Blend = 0x4000,
            Source_Layer = 0x8000
        };

        Blend(u16 unk0, s16 from, s16 to, u16 unk6, f32 weight, u32 unkC)
            : m_unk0(unk0), m_from(from), m_to(to), m_unk6(unk6), m_weight(weight), m_unkC(unkC)
        {
        }

        static u32 FromLayer(u16 i) { return i | Source_Layer; }
        static u32 FromBlend(u16 i) { return i | Source_Blend; }
        // What a source is after others were put before it
        static u16 Move(u32 source, u32 layers, u32 blends)
        {
            if (source & Source_Layer)
                return source + layers;
            return source + blends;
        }

        u16 m_unk0;
        u16 m_from;
        u16 m_to;
        u16 m_unk6;
        f32 m_weight;  // of m_to
        u32 m_unkC;
    };

    void UpdateTime(f32 time);
    void UpdateTree(f32 time);
    void UpdateAnimation(const Animation3D* animation, f32 time);
    // The argument isn't used
    bbool UpdateTracks(const Animation3DTreeResult* result);

    void ClearLayers();
    void SetLayers(Animation3DTreeResult& result);
    // Returns how much of it is used
    f32 AddLayer(const Animation3DTreeResultEntry& entry);
    void AddBlend(s16 from, s16 to, f32 weight);
    void SetLayer(const Animation3D* animation, f32 time);
    void ClearLastLayers();
    // Keeps the layers, to change from them to others over time
    void KeepLayers();
    void BlendLastLayers();

    Animation3DList* m_list;
    Animation3DSet* m_set;
    Animation3DTree* m_tree;
    Vector<ActorInput>* m_inputs;
    StringId m_node;
    Skeleton3D* m_skeleton;
    Animation3D* m_animation;
    f32 m_time;
    f32 m_frameTime;  // the time at which m_frame starts
    s32 m_frame;
    bbool m_isFrameFixed;
    Vec3 m_position;
    Vector<Matrix44> m_matrices;
    Vector<Animation3D::TrackState> m_trackStates;
    Vector<Blend> m_blends;
    Vector<Layer> m_layers;
    Vector<Blend> m_lastBlends;
    Vector<Layer> m_lastLayers;
    f32 m_lastWeight;  // -1 if the last layers aren't used
    f32 m_blendSpeed;
    f32 m_blendTime;  // that the tree still has to do
};

}  // namespace engine

#endif  // ENGINE_ANIMATION_3D_H
