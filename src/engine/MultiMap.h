#ifndef ENGINE_MULTI_MAP_H
#define ENGINE_MULTI_MAP_H

#include "Map.h"

namespace engine {

// A map that can have the same key more than once
template <class K, class V>
class MultiMap : public TreeBase<Pair<K, V> > {
public:
    typedef Pair<K, V> Value;
    typedef TreeValueNode<Value> Node;
    typedef typename Map<K, V>::Iterator Iterator;
    typedef Pair<Iterator, Iterator> Range;

    ~MultiMap() { this->clear(); }

    Iterator GetBegin() { return Iterator(static_cast<Node*>(this->m_header.m_left)); }
    Iterator GetEnd() { return Iterator(static_cast<Node*>(&this->m_header)); }

    Iterator Insert(const Value& x)
    {
        Node* parent = static_cast<Node*>(&this->m_header);
        Node* node = GetTop();
        while (node)
        {
            parent = node;
            if (IsLess(x.m_first, node))
                node = static_cast<Node*>(node->m_left);
            else
                node = static_cast<Node*>(node->m_right);
        }
        return Iterator(InsertAt(node, parent, x));
    }

    Iterator erase(Iterator i)
    {
        return Iterator(Erase(i.m_node));
    }

    Node* Erase(Node* node)
    {
        if (node == &this->m_header)
            return node;
        Node* next = static_cast<Node*>(TreeRoot::GetNext(node));
        TreeRoot::Remove(node, this->m_header.m_parent, this->m_header.m_left, this->m_header.m_right);
        Destroy(node);
        this->m_allocator.Deallocate(node);
        --this->m_count;
        return next;
    }

    // The nodes with the key
    Range FindRange(const K& key)
    {
        Node* last = FindLast(key);
        Node* first = FindFirst(key);
        return Range(Iterator(first), Iterator(last));
    }

private:
    Node*& GetTop() { return reinterpret_cast<Node*&>(this->m_header.m_parent); }

    // The first one that isn't less than the key
    Node* FindFirst(const K& key)
    {
        Node* node = GetTop();
        Node* found = static_cast<Node*>(&this->m_header);
        while (node)
        {
            if (node->m_value.m_first < key)
                goto right;
            found = node;
            node = static_cast<Node*>(node->m_left);
            continue;
        right:
            node = static_cast<Node*>(node->m_right);
        }
        return found;
    }

    // The first one that is greater than the key
    Node* FindLast(const K& key)
    {
        Node* node = GetTop();
        Node* found = static_cast<Node*>(&this->m_header);
        while (node)
        {
            if (key < node->m_value.m_first)
            {
                found = node;
                node = static_cast<Node*>(node->m_left);
            }
            else
                node = static_cast<Node*>(node->m_right);
        }
        return found;
    }

    bbool IsLess(const K& a, const Node* b) const
    {
        const K& key = b->m_value.m_first;
        return a < key;
    }

    static Node* InitNode(void* p, const Value& x) { return new (p) Node(x); }
    static Node* ConstructNode(void* p, const Value& x) { return InitNode(p, x); }
    Node* CreateNode(const Value& x) { return ConstructNode(Allocate(), x); }

    Node* Allocate()
    {
        if (this->IsStatic())
            return this->m_allocator.GetNodes() + this->GetCount();
        return this->m_allocator.Allocate(1, this, this->m_allocator.Get().GetMemoryId(108));
    }

    Node* InsertAt(Node* node, Node* parent, const Value& x)
    {
        TreeNode* made = CreateNode(x);
        bbool left;
        if (parent == &this->m_header || node || IsLess(x.m_first, parent))
            left = 1;
        else
            left = 0;
        TreeRoot::Insert(made, parent, left);
        return static_cast<Node*>(made);
    }
};

}  // namespace engine

#endif  // ENGINE_MULTI_MAP_H
