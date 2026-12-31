#ifndef ENGINE_ARCHIVE_H
#define ENGINE_ARCHIVE_H

#include "EngineTypes.h"

namespace engine {

class PointerTable;

// Memory that objects are written to, or read from
class Archive {
public:
    explicit Archive(bbool reading = 0);
    Archive(const void* data, u32 size);  // to read a copy of the data
    Archive(u32 capacity, u32 size, bbool reading);
    Archive(const Archive& x);
    ~Archive();

    Archive& operator=(const Archive& x);

    void Init(u32 capacity, u32 size, bbool reading);
    void Reserve(u32 capacity);

    // Pointers are saved as numbers. The table finds the new object for each
    // number that is read
    void CreatePointerTable();
    void AddPointer(void* p);
    void SerializePointer(void*& p);

    void Serialize(Archive& archive);

    void* GetData() { return m_data; }
    const void* GetData() const { return m_data; }
    s32 GetSize() const { return m_size; }
    bbool IsReading() const { return m_reading; }
    s32 GetPosition() const { return m_position; }
    void SetPosition(s32 position) { m_position = position; }
    void Clear()
    {
        delete m_data;
        m_data = NULL;
        m_position = 0;
        m_size = 0;
        m_capacity = 0;
    }
    // To read what has been written
    void StartReading()
    {
        m_position = 0;
        m_reading = 1;
    }

    void Serialize(f32& x)
    {
        u32* p = reinterpret_cast<u32*>(&x);
        Serialize(*p);
    }

    void SerializeBytes(void* data, u32 size)
    {
        if (!m_reading)
            Write(data, size);
        else
            Read(data, size);
    }
    template <class T>
    void SerializeBytes(T& x)
    {
        if (!m_reading)
            Write(&x, sizeof(x));
        else
            Read(&x, sizeof(x));
    }

    void Serialize(u32& x)
    {
        if (!m_reading)
            Write(&x, sizeof(x));
        else
        {
            x = *reinterpret_cast<u32*>(m_data + m_position);
            m_position += sizeof(x);
        }
    }
    void Serialize(void* data, const u32& size)
    {
        u32 count = size;
        if (!m_reading)
            Write(data, count);
        else
        {
            CopyMemory(data, m_data + m_position, count);
            m_position += count;
        }
    }

private:
    void Read(void* data, u32 size)
    {
        CopyMemory(data, m_data + m_position, size);
        m_position += size;
    }
    void Write(const void* data, u32 size)
    {
        s32 needed = size + m_size;
        if (needed > m_capacity)
            Reserve(needed * 2);
        CopyMemory(m_data + m_position, data, size);
        s32 end = m_position + size;
        if (end >= m_size)
            m_size = end;
        m_position = end;
    }

    u8* m_data;
    bbool m_reading;
    s32 m_position;
    s32 m_size;
    s32 m_capacity;
    PointerTable* m_pointers;
};

}  // namespace engine

#endif  // ENGINE_ARCHIVE_H
