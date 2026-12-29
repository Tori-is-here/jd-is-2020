#ifndef ENGINE_SINGLETON_H
#define ENGINE_SINGLETON_H

#include "EngineTypes.h"

namespace engine {

// One object of a class, which everyone can use
template <class T>
class Singleton {
public:
    Singleton() ALWAYS_INLINE { s_instance = static_cast<T*>(this); }
    virtual ~Singleton()
    {
        if (s_instance == this)
            s_instance = NULL;
    }

    static bbool Exists() { return s_instance != NULL; }

    static T* s_instance;
};

template <class T>
T* Singleton<T>::s_instance = NULL;

}  // namespace engine

#endif  // ENGINE_SINGLETON_H
