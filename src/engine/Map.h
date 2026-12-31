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
        bool operator!=(const Iterator& x) const { return m_node != x.m_node; }
        Value* operator->() const { return &m_node->m_value; }
        Iterator& operator++()
        {
            m_node = static_cast<Node*>(TreeRoot::GetNext(m_node));
            return *this;
        }
        Iterator operator++(int)
        {
            Iterator old = *this;
            ++*this;
            return old;
        }
        Iterator& operator--()
        {
            m_node = static_cast<Node*>(TreeRoot::GetPrevious(m_node));
            return *this;
        }

        Node* m_node;
    };

    class ConstIterator {
    public:
        ConstIterator(const Node* node) : m_node(node) {}

        const Value& operator*() const { return m_node->m_value; }
        const Value* operator->() const { return &m_node->m_value; }
        bool operator!=(const ConstIterator& x) const { return m_node != x.m_node; }
        ConstIterator& operator++()
        {
            m_node = static_cast<const Node*>(TreeRoot::GetNext(const_cast<Node*>(m_node)));
            return *this;
        }

        const Node* m_node;
    };

    typedef Pair<Iterator, bool> InsertResult;
    typedef Pair<Iterator, Iterator> Range;

    Iterator GetBegin() { return Iterator(static_cast<Node*>(this->m_header.m_left)); }
    Iterator GetEnd() { return Iterator(static_cast<Node*>(&this->m_header)); }
    ConstIterator GetBegin() const { return ConstIterator(static_cast<const Node*>(this->m_header.m_left)); }
    ConstIterator GetEnd() const { return ConstIterator(static_cast<const Node*>(&this->m_header)); }

    Iterator Find(const K& key) { return Iterator(FindNode(key)); }
    bbool Contains(const K& key) { return Find(key) != GetEnd(); }

    void Add(const K& key, const V& value) { InsertLarge(Value(key, value)); }

    // Where the key is. Does nothing if it is there already
    Iterator InsertPair(const K& key, const V& value) { return Insert(Value(key, value)).m_first; }

    void AddNew(const K& key, const V& value) { InsertNew(Value(key, value)); }

    // The value of the key, or NULL
    V* FindValue(const K& key)
    {
        Iterator i = Find(key);
        return i == GetEnd() ? NULL : &i->m_second;
    }

    // The node with the key, or the header
    Node* FindNode(const K& key)
    {
        Node* found = NULL;
        Node* node = static_cast<Node*>(this->m_header.m_parent);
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
        if (!found)
            goto none;
        if (IsLess(key, found->m_value.m_first))
        {
        none:
            found = static_cast<Node*>(&this->m_header);
        }
        return found;
    }

    V& operator[](const K& key)
    {
        Value& x = FindOrInsert(key);
        return x.m_second;
    }

    // The same as Get, but smaller where it is used
    V& GetOnce(const K& key)
    {
        Value& x = FindOrInsertOnce(key);
        return x.m_second;
    }
    // The same again, for keys that are classes
    V& GetShared(const K& key)
    {
        Value& x = FindOrInsertShared(key);
        return x.m_second;
    }
    // The same as operator[], but for larger values
    V& Get(const K& key)
    {
        Value& x = FindOrInsertLarge(key);
        return x.m_second;
    }

    Value& FindOrInsert(const K& key)
    {
        Iterator i = Find(key);
        if (i == GetEnd())
            return *InsertNew(Value(key, V())).m_first;
        return *i;
    }

    Value& FindOrInsertLarge(const K& key)
    {
        Iterator i = Find(key);
        if (i == GetEnd())
            return *InsertLarge(Value(key, V())).m_first;
        return *i;
    }
    Value& FindOrInsertOnce(const K& key) NEVER_INLINE
    {
        Iterator i = Find(key);
        if (i == GetEnd())
            return *InsertLarge(Value(key, V())).m_first;
        return *i;
    }

    Value& FindOrInsertShared(const K& key) NEVER_INLINE
    {
        Iterator i = Find(key);
        if (i == GetEnd())
            return *InsertShared(Value(key, V())).m_first;
        return *i;
    }

    Iterator erase(Iterator i)
    {
        Iterator next = i;
        if (i != GetEnd())
        {
            ++next;
            Node* node = i.m_node;
            TreeRoot::Remove(node, this->m_header.m_parent, this->m_header.m_left, this->m_header.m_right);
            Destroy(node);
            this->m_allocator.Deallocate(node);
            --this->m_count;
        }
        return next;
    }

    // All from first until last
    Iterator erase(Iterator first, Iterator last)
    {
        if (first == GetBegin() && last == GetEnd())
            this->clear();
        else
        {
            while (Iterator(first) != last)
                erase(first++);
        }
        return last;
    }
    void erase(const K& key)
    {
        Range range = FindRange(key);
        erase(range.m_first, range.m_second);
    }

    // The same as erase with a key, but with separate functions
    void Remove(const K& key)
    {
        Range range = FindRange(key);
        RemoveRange(range.m_first, range.m_second);
    }
    Iterator RemoveRange(Iterator first, Iterator last)
    {
        if (first == GetBegin() && last == GetEnd())
            this->clear();
        else
        {
            while (first != last)
            {
                Node* node = first.m_node;
                ++first;
                RemoveOne(node);
            }
        }
        return last;
    }
    Node* RemoveOne(Node* node) NEVER_INLINE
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
        Node* first = static_cast<Node*>(&this->m_header);
        Node* last = static_cast<Node*>(&this->m_header);
        Node* top = GetTop();
        Node* node2 = top;
        while (node2)
        {
            if (key < node2->m_value.m_first)
            {
                last = node2;
                node2 = static_cast<Node*>(node2->m_left);
            }
            else
                node2 = static_cast<Node*>(node2->m_right);
        }
        Node* node = top;
        while (node)
        {
            if (node->m_value.m_first < key)
                goto right;
            first = node;
            node = static_cast<Node*>(node->m_left);
            continue;
        right:
            node = static_cast<Node*>(node->m_right);
        }
        return Range(Iterator(first), Iterator(last));
    }

    // Does nothing if the key is there already
    InsertResult Insert(const Value& x) NEVER_INLINE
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
                return InsertResult(Iterator(InsertNode(parent, parent, x)), true);
            --i;
        }
        if (IsLess(GetKey()(*i), GetKey()(x)))
            return InsertResult(Iterator(InsertNode(node, parent, x)), true);
        return InsertResult(i, false);
    }

    // The same as Insert, but without a function of its own
    InsertResult InsertInPlace(const Value& x)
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
                return InsertResult(Iterator(InsertNode(parent, parent, x)), true);
            --i;
        }
        if (IsLess(GetKey()(*i), GetKey()(x)))
            return InsertResult(Iterator(InsertNode(node, parent, x)), true);
        return InsertResult(i, false);
    }

    // The same as Insert, but compiled in another way
    InsertResult InsertNew(const Value& x)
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

    // The same as Insert, but for larger values
    InsertResult InsertLarge(const Value& x)
    {
        Node* parent = static_cast<Node*>(&this->m_header);
        Node* node = GetTop();
        bbool less = 1;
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
                return InsertResult(Iterator(InsertLargeAt(parent, parent, x)), true);
            --i;
        }
        if (IsLess(GetKey()(*i), GetKey()(x)))
            return InsertResult(Iterator(InsertLargeAt(node, parent, x)), true);
        return InsertResult(i, false);
    }

    // The same as Insert, but for keys that are classes
    InsertResult InsertShared(const Value& x)
    {
        Node* parent = static_cast<Node*>(&this->m_header);
        Node* node = GetTop();
        bbool less = 1;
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
                return InsertResult(Iterator(InsertSharedAt(parent, parent, x)), true);
            --i;
        }
        if (IsLess(GetKey()(*i), GetKey()(x)))
            return InsertResult(Iterator(InsertSharedAt(node, parent, x)), true);
        return InsertResult(i, false);
    }

protected:
    struct Function {};
    struct GetKey : Function {
        const K& operator()(const Value& x) const { return x.m_first; }
    };

    Node*& GetTop() { return reinterpret_cast<Node*&>(this->m_header.m_parent); }
    bbool IsLess(const K& a, const K& b) const { return a < b; }
    bbool IsLess(const K& a, const Node* b) const
    {
        const K& key = b->m_value.m_first;
        return a < key;
    }

    static Node* InitNode(void* p, const Value& x) { return new (p) Node(x); }
    static Node* ConstructNode(void* p, const Value& x) { return InitNode(p, x); }
    Node* CreateNode(const Value& x) { return ConstructNode(Allocate(), x); }
    Node* InsertAt(Node* node, Node* parent, const Value& x)
    {
        TreeNode* made = CreateNode(x);
        bbool left;
        if (parent == &this->m_header || node || IsLess(GetKey()(x), parent))
            left = 1;
        else
            left = 0;
        TreeRoot::Insert(made, parent, left);
        return static_cast<Node*>(made);
    }

    Node* InsertLargeAt(Node* node, Node* parent, const Value& x)
    {
        Node* made;
        if (this->IsStatic())
            made = this->m_allocator.GetNodes() + this->GetCount();
        else
            made = this->m_allocator.Allocate(1, this, this->m_allocator.Get().GetMemoryId(108));
        InitNode(made, x);
        bbool left;
        if (parent == &this->m_header || node || IsLess(GetKey()(x), parent))
            left = 1;
        else
            left = 0;
        TreeRoot::Insert(made, parent, left);
        return made;
    }

    Node* InsertSharedAt(Node* node, Node* parent, const Value& x) NEVER_INLINE
    {
        Node* made = CreateNode(x);
        bbool left = parent == &this->m_header;
        if (!left)
            left = node != NULL;
        if (!left)
            left = IsLess(GetKey()(x), parent);
        TreeRoot::Insert(made, parent, left);
        return made;
    }

    Node* InsertNode(Node* node, Node* parent, const Value& x)
    {
        Node* made = CreateNode(x);
        bbool left = 1;
        bool atEdge = parent == &this->m_header || node;
        if (!atEdge)
        {
            if (!IsLess(GetKey()(x), parent))
                left = 0;
        }
        TreeRoot::Insert(made, parent, left);
        return static_cast<Node*>(made);
    }

    Node* Allocate()
    {
        if (this->IsStatic())
            return this->m_allocator.GetNodes() + this->GetCount();
        return this->m_allocator.Allocate(1, this, this->m_allocator.Get().GetMemoryId(108));
    }
};

}  // namespace engine

#endif  // ENGINE_MAP_H
