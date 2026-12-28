#ifndef ENGINE_TREE_H
#define ENGINE_TREE_H

#include "Vector.h"

namespace engine {

struct TreeNode {
    TreeNode();

    TreeNode* m_left;
    TreeNode* m_right;
    TreeNode* m_parent;
    u32 m_color;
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
    u32 GetCount() const;

    static TreeNode* GetPrevious(TreeNode* node);

    TreeNode m_header;
    u32 m_count;
};

// Where the nodes are, if they aren't allocated one by one
template <class T>
class TreeAllocator {
public:
    TreeAllocator() : m_nodes(NULL) {}

    void Deallocate(T*& node) ALWAYS_INLINE { Free(node); }

    T* m_nodes;
};

template <class T>
class TreeBase : public TreeRoot {
protected:
    typedef TreeValueNode<T> Node;

public:
    TreeBase() { Reset(); }
    ~TreeBase()
    {
        if (!IsStatic())
            clear();
    }

    bbool IsStatic() const { return m_allocator.m_nodes != NULL; }
    void clear()
    {
        DeleteNodes(m_header.m_parent);
        Reset();
    }

private:
    void DeleteNodes(TreeNode* node)
    {
        if (node)
        {
            Node* old;
            TreeNode* right;
            DeleteNodes(node->m_left);
            right = node->m_right;
            old = static_cast<Node*>(node);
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
