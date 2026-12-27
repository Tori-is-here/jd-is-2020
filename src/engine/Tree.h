#ifndef ENGINE_TREE_H
#define ENGINE_TREE_H

#include "Vector.h"

namespace engine {

struct TreeNode {
    TreeNode* m_left;
    TreeNode* m_right;
    TreeNode* m_parent;
    u32 m_color;
};

template <class T>
struct TreeValueNode : TreeNode {
    T m_value;
};

class TreeRoot {
public:
    void Reset();

    TreeNode m_header;
    u32 m_count;
    bbool m_static;
};

template <class T>
class TreeBase : public TreeRoot {
    typedef TreeValueNode<T> Node;

public:
    ~TreeBase()
    {
        if (!IsStatic())
            clear();
    }

    bbool IsStatic() const { return m_static != 0; }
    void clear()
    {
        DeleteNodes(static_cast<Node*>(m_header.m_parent));
        Reset();
    }

private:
    void DeleteNodes(Node* node)
    {
        if (node)
        {
            DeleteNodes(static_cast<Node*>(node->m_left));
            Node* right = static_cast<Node*>(node->m_right);
            Destroy(node);
            Free(node);
            DeleteNodes(right);
        }
    }
};

template <class T>
class Tree : public TreeBase<T> {
public:
    ~Tree() {}
};

}  // namespace engine

#endif  // ENGINE_TREE_H
