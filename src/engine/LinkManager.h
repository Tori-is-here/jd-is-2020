#ifndef ENGINE_LINK_MANAGER_H
#define ENGINE_LINK_MANAGER_H

#include "ObjectReference.h"
#include "Singleton.h"

namespace engine {

// Knows which actors are linked to which others. The names are guesses
class LinkManager : public Singleton<LinkManager> {
public:
    void Add(const ObjectReference& parent, const ObjectReference& child);
    void Remove(const ObjectReference& parent);
};

}  // namespace engine

#endif  // ENGINE_LINK_MANAGER_H
