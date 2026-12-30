#ifndef ENGINE_OBJECT_REFERENCE_H
#define ENGINE_OBJECT_REFERENCE_H

#include "HandleTable.h"

namespace engine {

// Refers to an object that may be gone already
class ObjectReference {
public:
    // Refers to nothing
    static const ObjectReference c_none;

    ObjectReference() {}
    ObjectReference(const Handle& handle) : m_handle(handle) {}
    ObjectReference(const ObjectReference& x) : m_handle(x.m_handle) {}

    bbool operator==(const ObjectReference& x) const { return m_handle == x.m_handle; }
    bbool operator<(const ObjectReference& x) const { return m_handle < x.m_handle; }
    const Handle& GetHandle() const { return m_handle; }
    void* Get() const { return HandleTable::Get(m_handle); }
    // For one that refers to something
    void* GetValid() const { return GetHandles()->Get(m_handle.GetIndex(), m_handle.GetThread(), m_handle.GetGeneration()); }

private:
    Handle m_handle;
};

}  // namespace engine

#endif  // ENGINE_OBJECT_REFERENCE_H