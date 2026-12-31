#ifndef ENGINE_RESOURCE_SET_H
#define ENGINE_RESOURCE_SET_H

#include "CompactVector.h"
#include "OneOrMany.h"
#include "ResourceKey.h"

namespace engine {

// The resources that an object uses. Its children are the sets that it also
// needs. The names are guesses
class ResourceSet {
public:
    ResourceSet();
    ~ResourceSet();

    TextureReference Load(u32 type, const ResourceKey& key);
    void Add(const TextureReference& x);
    void Remove(const TextureReference& x);

    // Loads all of them, until StopLoading is called as often
    void StartLoading();
    void StopLoading();
    void UpdateReady();

    void AddChild(ResourceSet* child);
    void RemoveChild(ResourceSet* child);
    void RemoveParents();
    void RemoveChildren();
    // Its children are kept
    void Clear();

    u32 GetId() const { return m_id; }
    bbool IsReady() const { return m_isReady; }
    OneOrMany<u32>& GetParents() { return m_parents; }
    OneOrMany<u32>& GetChildren() { return m_children; }

private:
    friend class Resources;

    const u32& GetParent(u32 i) const { return m_parents[i]; }
    void AddReference(const TextureReference& x);
    void SetParentsNotReady();

    u32 m_id;
    CompactVector<TextureReference> m_resources;
    OneOrMany<u32> m_parents;  // their ids
    OneOrMany<u32> m_children;
    u32 m_loadCount : 31;
    u32 m_isReady : 1;  // all of them are loaded, and those of its children
};

}  // namespace engine

#endif  // ENGINE_RESOURCE_SET_H
