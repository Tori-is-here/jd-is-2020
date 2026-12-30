#ifndef ENGINE_LINK_MANAGER_H
#define ENGINE_LINK_MANAGER_H

#include "Map.h"
#include "ObjectReference.h"
#include "Singleton.h"
#include "Vector.h"

namespace engine {

// Knows which actors are linked to which others. The names are guesses
class LinkManager {
public:
    void Add(const ObjectReference& parent, const ObjectReference& child);
    // Removes all links to its children
    void Remove(const ObjectReference& parent);

    // Or NULL
    Vector<ObjectReference>* GetChildren(const ObjectReference& parent);

private:
    typedef Map<ObjectReference, Vector<ObjectReference> > Links;

    void AddChild(const ObjectReference& parent, const ObjectReference& child);
    void AddParent(const ObjectReference& parent, const ObjectReference& child);
    void RemoveChild(const ObjectReference& parent, const ObjectReference& child);
    void RemoveParent(const ObjectReference& parent, const ObjectReference& child);

    Links m_children;
    Links m_parents;
};

}  // namespace engine

#endif  // ENGINE_LINK_MANAGER_H