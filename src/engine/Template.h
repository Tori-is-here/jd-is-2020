#ifndef ENGINE_TEMPLATE_H
#define ENGINE_TEMPLATE_H

#include "ObjectFactory.h"
#include "Path.h"
#include "TextureReference.h"
#include "Vector.h"

namespace engine {

class ResourceSet;

// What objects have in common that were made from the same file
class TemplateObject : public FactoryObject {
public:
    static const u32 c_id = 0xCA5ECDC2;

    static bbool IsClassId(u32 id) { return id == c_id; }

    TemplateObject() : m_inBlock(0), m_unk8(0) {}
    virtual ~TemplateObject() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return id == c_id; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    // Its parts aren't allocated one by one
    virtual void SetInBlock() { m_inBlock = 1; }

    bbool IsInBlock() const { return m_inBlock; }
    u32 GetUnk8() const { return m_unk8; }

protected:
    bbool m_inBlock;
    u32 m_unk8;
};

// One that is kept as long as it has users
class SharedTemplate : public TemplateObject {
public:
    static const u32 c_id = 0xD640A4AC;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return TemplateObject::IsClassId(id);
    }

    SharedTemplate() : m_unkC(1), m_users(0), m_resourceSet(NULL) {}
    virtual ~SharedTemplate() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return TemplateObject::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool Load(bbool unk) { return 1; }
    virtual void Unload(bbool unk) {}

    const Path& GetPath() const { return m_path; }
    void SetPath(const Path& x) { m_path = x; }
    void AddUser() { ++m_users; }
    ResourceSet* GetResourceSet() const { return m_resourceSet; }

    TextureReference LoadTexture(u32 unk, const Path& path);
    void UnloadTexture(const TextureReference& x);
    // Makes the resource set, unless the object is only loaded again
    void MakeResourceSet(bbool isReload);
    void RemoveResourceSet(bbool isReload);

protected:
    bool m_unkC;
    Path m_path;
    u32 m_users;
    ResourceSet* m_resourceSet;
};

class TemplatePickable : public SharedTemplate {
public:
    static const u32 c_id = 0x7D85E599;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return SharedTemplate::IsClassId(id);
    }

    TemplatePickable();
    virtual ~TemplatePickable() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return SharedTemplate::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool Load(bbool unk);
    virtual void Unload(bbool unk);

private:
    Vector<String8> m_tags;
    u32 m_unk3C;
    u32 m_unk40;
    u32 m_unk44;
};

}  // namespace engine

#endif  // ENGINE_TEMPLATE_H