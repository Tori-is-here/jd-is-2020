#ifndef ENGINE_SOUND_MODIFIERS_H
#define ENGINE_SOUND_MODIFIERS_H

#include "SoundModifier.h"

namespace engine {

// The names of the classes are confirmed by their ids

// Makes a sound quieter if it is far from the center of the screen
class ScreenRollOff : public SoundModifier {
public:
    static const u32 c_id = 0x4EDC3030;

    ScreenRollOff() : m_near(0.0f), m_far(2.0f) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == SoundModifier::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) ScreenRollOff; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual f32 GetVolume(const SoundInstance* sound);

private:
    f32 m_near;
    f32 m_far;
};

// The same with other distances for the directions
class ScreenRollOffXY : public SoundModifier {
public:
    static const u32 c_id = 0x6C8F3C79;

    ScreenRollOffXY() : m_usesX(1), m_usesY(1), m_nearX(0.0f), m_farX(2.0f), m_nearY(0.0f), m_farY(2.0f) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == SoundModifier::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) ScreenRollOffXY; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual f32 GetVolume(const SoundInstance* sound);

private:
    bbool m_usesX;
    bbool m_usesY;
    f32 m_nearX;
    f32 m_farX;
    f32 m_nearY;
    f32 m_farY;
};

// Makes a sound quieter if it is far behind or in front of the listener
class ZRollOff : public SoundModifier {
public:
    static const u32 c_id = 0xDA9B18F2;

    ZRollOff() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == SoundModifier::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) ZRollOff; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual f32 GetVolume(const SoundInstance* sound);

private:
    f32 m_far;
    f32 m_near;
};

// Plays a sound at the side of the screen where it is
class SpatializedPanning : public SoundModifier {
public:
    static const u32 c_id = 0x6922689D;

    SpatializedPanning() : m_near(0.5f), m_far(2.0f) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == SoundModifier::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) SpatializedPanning; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual f32 GetPan(const SoundInstance* sound);

private:
    f32 m_near;
    f32 m_far;
};

// Makes a sound higher when it comes nearer
class Doppler : public SoundModifier {
public:
    static const u32 c_id = 0xF0C59556;

    Doppler() : m_strength(1.0f) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == SoundModifier::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) Doppler; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual f32 GetPitch(const SoundInstance* sound);
    virtual bbool Unk30() { return 1; }

private:
    f32 m_strength;
};

}  // namespace engine

#endif  // ENGINE_SOUND_MODIFIERS_H
