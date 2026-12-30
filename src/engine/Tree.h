#ifndef ENGINE_TREE_H
#define ENGINE_TREE_H

#include "Vector.h"

namespace engine {

struct TreeNode {
    enum Color { Color_Red, Color_Black };

    TreeNode();
    TreeNode(const TreeNode& x);

    TreeNode* m_left;
    TreeNode* m_right;
    TreeNode* m_parent;
    Color m_color;
};

template <class T>
struct TreeValueNode : TreeNode {
    TreeValueNode(const T& x) : m_value(x) {}

    T m_value;
};

// The part of a tree that doesn't depend on the type of its values
class TreeRoot {
public:
    TreeRoot();

    void Reset();
    void Insert(TreeNode* node, TreeNode* parent, bbool left);
    void Remove(TreeNode* node, TreeNode*& top, TreeNode*& first, TreeNode*& last);
    bbool IsEmpty() const;
    u32 GetCount() const;

    static TreeNode* GetFirst(TreeNode* node);
    static TreeNode* GetLast(TreeNode* node);
    static TreeNode* GetPrevious(TreeNode* node);
    static TreeNode* GetNext(TreeNode* node);

    TreeNode m_header;
    u32 m_count;

private:
    void BalanceInserted(TreeNode* node);
    void RotateLeft(TreeNode* node, TreeNode*& top);
    void RotateRight(TreeNode* node, TreeNode*& top);
    TreeNode* GetLeftSibling(TreeNode* node);
    TreeNode* GetRightSibling(TreeNode* node);
};

// Where the nodes are, if they aren't allocated one by one
template <class T>
struct TreeNodes {
    TreeNodes() : m_nodes(NULL) {}

    T*& GetNodes() { return m_nodes; }

    T* m_nodes;
};

template <class T>
class TreeAllocator : public Allocator<T>, public TreeNodes<T> {
public:
    TreeAllocator() {}
    TreeAllocator(const TreeAllocator& x) : Allocator<T>(x) {}

    Allocator<T>& Get() { return GetBase(); }
    const Allocator<T>& Get() const { return *this; }
    Allocator<T>& GetBase() { return *this; }

    void Deallocate(T*& node) ALWAYS_INLINE
    {
        T* p = node;
        Free(p);
    }
};

template <class T>
class TreeBase : public TreeRoot {
protected:
    typedef TreeValueNode<T> Node;

public:
    TreeBase() { Reset(); }
    TreeBase(const TreeBase& x) : TreeRoot(x), m_allocator(x.m_allocator)
    {
        m_allocator.Get() = x.m_allocator.Get();
        Reset();
        *this = x;
    }
    ~TreeBase()
    {
        if (!IsStatic())
            clear();
    }

    TreeBase& operator=(const TreeBase& x)
    {
        if (&x == this)
            return *this;
        m_allocator.Get() = x.m_allocator.Get();
        clear();
        if (x.GetCount() == 0)
            Reset();
        else
        {
            GetTop() = CopyNodes(static_cast<const Node*>(x.m_header.m_parent), &m_header);
            GetFirstNode() = GetFirst(GetTop());
            GetLastNode() = GetLast(GetTop());
            m_count = x.m_count;
        }
        return *this;
    }

    bbool IsStatic() const { return m_allocator.m_nodes != NULL; }
    // Uses memory that isn't the tree's own
    void SetStatic(void* nodes)
    {
        if (!m_allocator.GetNodes())
            clear();
        m_allocator.GetNodes() = static_cast<Node*>(nodes);
    }
    void clear()
    {
        DeleteNodes(GetTop());
        Reset();
    }

private:
    TreeNode*& GetTop() ALWAYS_INLINE { return m_header.m_parent; }
    TreeNode*& GetFirstNode() { return m_header.m_left; }
    TreeNode*& GetLastNode() { return m_header.m_right; }

    // The node, and everything under it
    Node* CopyNodes(const Node* x, TreeNode* parent)
    {
        Node* top = m_allocator.Allocate(1, this, m_allocator.Get().GetMemoryId(108));
        Construct(top, *x);
        top->m_parent = parent;
        if (x->m_right)
            top->m_right = CopyNodes(static_cast<const Node*>(x->m_right), top);
        parent = top;
        x = static_cast<const Node*>(x->m_left);
        while (x)
        {
            Node* node = m_allocator.Allocate(1, this, m_allocator.Get().GetMemoryId(108));
            Construct(node, *x);
            parent->m_left = node;
            node->m_parent = parent;
            if (x->m_right)
                node->m_right = CopyNodes(static_cast<const Node*>(x->m_right), node);
            parent = node;
            x = static_cast<const Node*>(x->m_left);
        }
        return top;
    }

    void DeleteNodes(TreeNode* node)
    {
        if (node)
        {
            DeleteNodes(node->m_left);
            TreeNode* right = node->m_right;
            Node* old = static_cast<Node*>(node);
            Destroy(old);
            m_allocator.Deallocate(old);
            old = NULL;
            DeleteNodes(right);
        }
    }

protected:
    TreeAllocator<Node> m_allocator;
};

template <class T>
class Tree : public TreeBase<T> {
public:
    ~Tree() {}
};

}  // namespace engine

#endif  // ENGINE_TREE_H
