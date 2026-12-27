#ifndef ENGINE_LIST_H
#define ENGINE_LIST_H

#include "Vector.h"

namespace engine {

struct ListNode {
    ListNode* m_previous;
    ListNode* m_next;
};

template <class T>
struct ListValueNode : ListNode {
    T m_value;
};

template <class T>
class ListBase {
public:
    ~ListBase() {}

    ListNode m_header;
    u32 m_count;
};

template <class T>
class List : public ListBase<T> {
    typedef ListValueNode<T> Node;

public:
    ~List();

    void clear()
    {
        ListNode* node = this->m_header.m_next;
        while (node != &this->m_header)
        {
            Node* old = static_cast<Node*>(node);
            node = node->m_next;
            Destroy(old);
            Free(old);
        }
        this->m_count = 0;
        this->m_header.m_next = &this->m_header;
        this->m_header.m_previous = &this->m_header;
    }
};

template <class T>
List<T>::~List()
{
    clear();
}

}  // namespace engine

#endif  // ENGINE_LIST_H
