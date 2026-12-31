#ifndef ENGINE_MUSIC_TREE_H
#define ENGINE_MUSIC_TREE_H

#include "BlendTree.h"
#include "Path.h"
#include "StringId.h"
#include "TextureReference.h"
#include "Vector.h"

namespace engine {

class Actor;
class ActorTemplate;
class MusicComponent_Template;
class MusicPartResource;

// A file that can be played as a part of the music
class MusicPart_Template {
public:
    MusicPart_Template();
    ~MusicPart_Template();

    static const char* GetTypeName();

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    StringId m_name;
    Path m_path;
    u32 m_unk1C;
    u32 m_unk20;
    s32 m_unk24;
};

class MusicPartSet_Template {
public:
    MusicPartSet_Template();
    ~MusicPartSet_Template();

    static const char* GetTypeName();

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    Vector<MusicPart_Template> m_parts;
};

// The part that a tree has chosen. The names are guesses
class MusicTreeResult : public BlendTreeResult<MusicTreeResult> {
public:
    struct Context;

    MusicTreeResult() : m_unk10(0), m_unk18(0), m_unk1C(1) {}

    virtual ~MusicTreeResult() {}
    virtual void Append(const MusicTreeResult& x);

    u32 m_unk10;
    StringId m_part;
    u32 m_unk18;
    bbool m_unk1C;
};

// Chooses the part that is played next
class MusicTree_Template : public BlendTreeTemplate<MusicTreeResult> {
public:
    MusicTree_Template();

    static const char* GetTypeName();

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    u32 m_music;  // the id of the music that it belongs to
};

class MusicTree : public BlendTree<MusicTreeResult> {
public:
    MusicTree() {}
    virtual ~MusicTree();

    virtual void SerializeMembers(Serializer& serializer, u32 flags);
};

// The music that a tree makes. The sound manager keeps it, also when there is
// a new scene
class Music {
public:
    Music();
    virtual ~Music();
    // The part with this name, or NULL
    virtual MusicPartResource* FindPart(const StringId& name);

    void Init(Actor* actor, const MusicComponent_Template* x);
    void Release();
    void Start();

    const MusicTree_Template* GetTree() const { return m_treeTemplate; }
    u32 GetId() const { return m_id; }
    void SetInput(StringId name, u32 value)
    {
        u32 count = m_inputs.size();
        for (u32 i = 0; i < count; ++i)
        {
            ActorInput& input = m_inputs[i];
            if (input.m_name == name)
            {
                input.m_uint = value;
                break;
            }
        }
    }

private:
    Vector<TextureReference> m_parts;
    const MusicTree_Template* m_treeTemplate;
    Map<f32, StringId> m_markers;  // of all parts, one after the other
    MusicTree* m_tree;
    const MusicComponent_Template* m_template;
    ActorTemplate* m_actorTemplate;
    u32 m_id;
    Vector<ActorInput> m_inputs;
};

}  // namespace engine

#endif  // ENGINE_MUSIC_TREE_H
