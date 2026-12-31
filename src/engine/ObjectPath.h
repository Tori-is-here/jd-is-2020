#ifndef ENGINE_OBJECT_PATH_H
#define ENGINE_OBJECT_PATH_H

#include "ObjectReference.h"
#include "String8.h"
#include "Vector.h"

namespace engine {

class Serializer;

// The name of the class. It is in a template so that the files share it
template <class T>
struct ObjectPathName {
    static char s_name[];
};

template <class T>
char ObjectPathName<T>::s_name[] = "ObjectPath";

// Where an object is in the scenes: the way from another object to it, and its
// name
class ObjectPath {
public:
    struct Level {
        Level() : m_isParent(0) {}
        Level(const Level& x) : m_name(x.m_name), m_isParent(x.m_isParent) {}

        static const char* GetTypeName();
        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

        bbool operator!=(const Level& x) const { return !(m_name == x.m_name) || m_isParent != x.m_isParent; }

        String8 m_name;
        bbool m_isParent;  // it goes up, and doesn't have a name
    };

    ObjectPath();
    ~ObjectPath();

    static const char* GetTypeName() { return ObjectPathName<ObjectPath>::s_name; }

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);
    void GetText(String8& text) const;
    bbool IsEmpty() const;
    static bbool IsSceneName(const String8& name);
    static bbool IsParentName(const String8& name);
    const Vector<Level>& GetLevels() const { return m_levels; }
    const String8& GetName() const { return m_name; }
    bbool IsAbsolute() const { return m_isAbsolute; }
    // The object that was found last
    const ObjectReference& GetObject() const { return m_object; }
    void SetObject(const ObjectReference& x) const { m_object = x; }
    void SetName(const String8& x)
    {
        m_name = x;
        m_object.Clear();
    }
    void ClearName()
    {
        m_name.Clear();
        m_object.Clear();
    }
    void Clear()
    {
        m_levels.clear();
        ClearName();
    }
    void AddLevel(const Level& x) { m_levels.push_back(x); }
    void SetAbsolute(bbool x) { m_isAbsolute = x; }
    bbool operator<(const ObjectPath& x) const;

private:
    Vector<Level> m_levels;
    String8 m_name;
    mutable ObjectReference m_object;
    bbool m_isAbsolute;
};

}  // namespace engine

#endif  // ENGINE_OBJECT_PATH_H
