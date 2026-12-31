#ifndef ENGINE_TEMPLATE_LIST_H
#define ENGINE_TEMPLATE_LIST_H

#include "Path.h"
#include "Vector.h"

namespace engine {

// Templates that are in use. The name is a guess
class TemplateList {
public:
    TemplateList() {}
    ~TemplateList();

    void Add(const Path& path);
    // Releases them
    void Clear();

private:
    Vector<Path> m_paths;
};

}  // namespace engine

#endif  // ENGINE_TEMPLATE_LIST_H
