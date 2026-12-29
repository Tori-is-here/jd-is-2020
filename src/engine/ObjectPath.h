#ifndef ENGINE_OBJECT_PATH_H
#define ENGINE_OBJECT_PATH_H

#include "EngineTypes.h"

namespace engine {

class Serializer;

// The name of the class. It is in a template so that the files share it
template <class T>
struct ObjectPathName {
    static char s_name[];
};

template <class T>
char ObjectPathName<T>::s_name[] = "ObjectPath";

// Where an object is in the scenes
class ObjectPath {
public:
    static const char* GetTypeName() { return ObjectPathName<ObjectPath>::s_name; }

    void Serialize(Serializer& serializer, u32 flags);
};

}  // namespace engine

#endif  // ENGINE_OBJECT_PATH_H
