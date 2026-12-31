#ifndef ENGINE_SOUND_CATEGORIES_H
#define ENGINE_SOUND_CATEGORIES_H

#include "Engine.h"
#include "ObjectReference.h"
#include "SoundDescriptor.h"
#include "StringId.h"
#include "Vector.h"

namespace engine {

class Serializer;
class SoundInstance;

// The names in this file are guesses

// How many sounds of a category can be played at the same time
struct SoundCategory_Template {
    static const char* GetTypeName() { return GetName(); }
    static const char* GetName() NEVER_INLINE;

    SoundCategory_Template() : m_count(-1), m_mode(SoundDescriptor_Template::UnkB4_Unk0) {}

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    StringId m_name;
    u32 m_count;
    SoundDescriptor_Template::UnkB4 m_mode;
};

inline const char* SoundCategory_Template::GetName() { return NULL; }

// The sounds of a category, or the ones that an actor plays with the same
// descriptor
class SoundCategory {
public:
    SoundCategory(ObjectReference actor, StringId name, SoundDescriptor_Template::UnkB4 mode, u32 count)
        : m_actor(actor), m_name(name), m_mode(mode), m_count(count), m_userCount(0)
    {
        m_instances.Reserve(m_count);
    }

    void Add(SoundInstance* x) NEVER_INLINE;
    void Remove(SoundInstance* x);
    bbool IsOf(const ObjectReference& actor, const StringId& name) const { return m_actor == actor && m_name == name; }

    // Whether another sound can be played, maybe instead of an older one
    bbool CanAdd() const
    {
        bbool hasSpace = m_instances.size() < m_count;
        bbool isStrict = m_mode == SoundDescriptor_Template::UnkB4_Unk0 || m_mode == SoundDescriptor_Template::UnkB4_Unk3;
        return hasSpace || !isStrict;
    }
    bbool IsShared() const { return m_mode == SoundDescriptor_Template::UnkB4_Unk3; }

    ObjectReference m_actor;
    StringId m_name;
    SoundDescriptor_Template::UnkB4 m_mode;
    u32 m_count;
    s32 m_userCount;  // if the sound is shared
    Vector<SoundInstance*> m_instances;
};

class SoundCategories {
public:
    SoundCategories();
    ~SoundCategories();

    void Init(const Vector<SoundCategory_Template>& categories);
    // Deletes the ones of actors that have no sounds left
    void DeleteUnused();
    // Returns whether the sound can be played
    bbool Add(SoundInstance* x, ObjectReference actor, const SoundDescriptor_Template* descriptor);
    // The sound that is played already, if it is the only one
    SoundInstance* Share(const SoundDescriptor_Template* descriptor);
    // Returns how many still use it
    s32 Unshare(SoundInstance* x);
    // Its index, or -1
    s32 Find(StringId name) const;

private:
    SoundCategory* Find(ObjectReference actor, StringId name) const;

    Vector<SoundCategory*> m_actorCategories;
    Vector<SoundCategory*> m_categories;
};

inline bbool SoundManager::AddToCategories(SoundInstance* x, const ObjectReference& actor, const SoundDescriptor_Template* descriptor)
{
    return m_categories->Add(x, actor, descriptor);
}

}  // namespace engine

#endif  // ENGINE_SOUND_CATEGORIES_H
