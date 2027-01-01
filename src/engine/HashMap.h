#ifndef ENGINE_HASH_MAP_H
#define ENGINE_HASH_MAP_H

#include "Memory.h"

#include <cstring>

namespace engine {

// Numbers with a value each. Those with the same remainder are in one list
template <class V>
class HashMap {
public:
    struct Node {
        Node(s32 key, V value) : m_key(key), m_value(value), m_next(NULL) {}

        s32 m_key;
        V m_value;
        Node* m_next;
    };

    explicit HashMap(u32 bucketCount = 37) : m_bucketCount(bucketCount)
    {
        m_size = 0;
        m_buckets = NULL;
    }
    ~HashMap()
    {
        Clear();
        if (m_buckets)
            Free(m_buckets);
    }

    void Clear()
    {
        if (m_buckets)
        {
            for (u32 i = 0; i < m_bucketCount; ++i)
            {
                while (m_buckets[i])
                {
                    Node*& first = m_buckets[i];
                    Node* node = first;
                    first = node->m_next;
                    Free(node);
                }
            }
        }
        m_size = 0;
    }

    void Insert(const s32& key, const V& value)
    {
        if (!m_buckets)
        {
            u32 size = m_bucketCount * sizeof(Node*);
            m_buckets = static_cast<Node**>(Allocate(size, MemoryId_HashMap));
            memset(m_buckets, 0, size);
        }
        u32 i = key % m_bucketCount;
        for (Node* node = m_buckets[i]; node; node = node->m_next)
        {
            if (key == node->m_key)
            {
                new (&node->m_key) s32(key);
                new (&node->m_value) V(value);
                return;
            }
        }
        void* memory = Allocate(sizeof(Node), MemoryId_Std);
        s32 newKey = key;
        Node* node = new (memory) Node(newKey, value);
        node->m_next = m_buckets[i];
        m_buckets[i] = node;
        ++m_size;
    }

    V* Find(const s32& key) const
    {
        if (m_buckets)
        {
            for (Node* node = m_buckets[key % m_bucketCount]; node; node = node->m_next)
            {
                if (key == node->m_key)
                    return &node->m_value;
            }
        }
        return NULL;
    }

private:
    u32 m_unk0;
    u32 m_size;
    u32 m_bucketCount;
    Node** m_buckets;
    u32 m_unk10;
};

}  // namespace engine

#endif  // ENGINE_HASH_MAP_H
