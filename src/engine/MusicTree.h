#ifndef ENGINE_MUSIC_TREE_H
#define ENGINE_MUSIC_TREE_H

#include "BlendTree.h"
#include "Path.h"
#include "StringId.h"
#include "Vector.h"

namespace engine {

class Actor;
class MusicComponent_Template;
class MusicTreeResult;

// A file that can be played as a part of the music
class MusicPart_Template {
public:
    MusicPart_Template();
    ~MusicPart_Template();

    static const char* GetTypeName();

    void Serialize(Serializer& serializer, u32 flags);

    StringId m_name;
    Path m_path;
    u32 m_unk1C;
    u32 m_unk20;
    u32 m_unk24;
};

class MusicPartSet_Template {
public:
    MusicPartSet_Template();
    ~MusicPartSet_Template();

    static const char* GetTypeName();

    void Serialize(Serializer& serializer, u32 flags);

    Vector<MusicPart_Template> m_parts;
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

// The music that a tree makes. The sound manager keeps it, also when there is
// a new scene
class Music {
public:
    Music();
    virtual ~Music();

    void Init(Actor* actor, const MusicComponent_Template* x);
    void Release();
    void Start();

    const MusicTree_Template* GetTree() const { return m_tree; }

private:
    Vector<Texture*> m_resources;
    const MusicTree_Template* m_tree;
    u8 m_unk14[0x34];
};

}  // namespace engine

#endif  // ENGINE_MUSIC_TREE_H
