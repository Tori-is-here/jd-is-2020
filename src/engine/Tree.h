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
class TreeAllocator {
public:
    TreeAllocator() : m_nodes(NULL) {}

    void Deallocate(T*& node) ALWAYS_INLINE
    {
        T* p = node;
        Free(p);
    }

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
