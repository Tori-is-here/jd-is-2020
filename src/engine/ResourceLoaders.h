#ifndef ENGINE_RESOURCE_LOADERS_H
#define ENGINE_RESOURCE_LOADERS_H

#include "ResourceLoader.h"
#include "Vector.h"

namespace engine {

// All loaders. Each resource is loaded by the first one that accepts it
class ResourceLoaders {
public:
    ResourceLoaders();
    ~ResourceLoaders();

    void Init();
    void Shutdown(bbool now);
    void Load(Resource* x);
    void Unload(Resource* x);
    void Update();

private:
    ResourceLoader* Find(Resource* x);

    Vector<ResourceLoader*> m_loaders;
};

}  // namespace engine

#endif  // ENGINE_RESOURCE_LOADERS_H
