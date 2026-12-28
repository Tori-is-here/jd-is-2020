#ifndef ENGINE_MAP_H
#define ENGINE_MAP_H

#include "Tree.h"

namespace engine {

template <class A, class B>
struct Pair {
    Pair(const A& first, const B& second) : m_first(first), m_second(second) {}
    Pair(const Pair& x) : m_first(x.m_first), m_second(x.m_second) {}

    A m_first;
    B m_second;
};

template <class K, class V>
class Map : public TreeBase<Pair<K, V> > {
public:
    typedef Pair<K, V> Value;
    typedef TreeValueNode<Value> Node;

    class Iterator {
    public:
        Iterator(Node* node) : m_node(node) {}

        Value& operator*() const { return m_node->m_value; }
        bool operator==(const Iterator& x) const { return m_node == x.m_node; }
        Iterator& operator--()
        {
            m_node = static_cast<Node*>(TreeRoot::GetPrevious(m_node));
            return *this;
        }

        Node* m_node;
    };

    typedef Pair<Iterator, bool> InsertResult;

    Iterator GetBegin() { return Iterator(static_cast<Node*>(this->m_header.m_left)); }
    Node* GetEnd() { return static_cast<Node*>(&this->m_header); }

    Node* Find(const K& key)
    {
        Node* found = NULL;
        Node* node = static_cast<Node*>(this->m_header.m_parent);
        while (node)
        {
            if (node->m_value.m_first >= key)
            {
                found = node;
                node = static_cast<Node*>(node->m_left);
            }
            else
                node = static_cast<Node*>(node->m_right);
        }
        if (!found)
            goto none;
        if (key < found->m_value.m_first)
        {
        none:
            found = static_cast<Node*>(&this->m_header);
        }
        return found;
    }

    V& operator[](const K& key) { return FindOrInsert(key).m_second; }

    Value& FindOrInsert(const K& key)
    {
        Node* node = Find(key);
        if (node == static_cast<Node*>(&this->m_header))
        {
            Value& made = *Insert(Value(key, V())).m_first;
            return made;
        }
        return node->m_value;
    }

    InsertResult Insert(const Value& x)
    {
        Node* parent = static_cast<Node*>(&this->m_header);
        bbool less;
        Node* node = GetTop();
        less = 1;
        while (node)
        {
            parent = node;
            less = IsLess(GetKey()(x), node);
            node = static_cast<Node*>(less ? node->m_left : node->m_right);
        }
        Iterator i(parent);
        if (less)
        {
            if (i == GetBegin())
                return InsertResult(Iterator(InsertAt(parent, parent, x)), true);
            --i;
        }
        if (IsLess(GetKey()(*i), GetKey()(x)))
            return InsertResult(Iterator(InsertAt(node, parent, x)), true);
        return InsertResult(i, false);
    }

private:
    struct Function {};
    struct GetKey : Function {
        const K& operator()(const Value& x) const { return x.m_first; }
    };

    Node*& GetTop() { return reinterpret_cast<Node*&>(this->m_header.m_parent); }
    bbool IsLess(const K& a, const K& b) const { return a < b; }
    bbool IsLess(const K& a, const Node* b) const { return a < b->m_value.m_first; }

    Node* InsertAt(Node* node, Node* parent, const Value& x)
    {
        TreeNode* made = new (Allocate()) Node(x);
        TreeRoot::Insert(made, parent, parent == &this->m_header || node || x.m_first < parent->m_value.m_first);
        return static_cast<Node*>(made);
    }

    void* Allocate()
    {
        if (this->m_allocator.m_nodes)
            return this->m_allocator.m_nodes + this->GetCount();
        return engine::Allocate(sizeof(Node), 1);
    }
};

}  // namespace engine

#endif  // ENGINE_MAP_H
