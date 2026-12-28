#include "Tree.h"

namespace engine {

TreeRoot::TreeRoot() : m_count(0) {}

void TreeRoot::Insert(TreeNode* node, TreeNode* parent, bbool left)
{
    if (left)
    {
        parent->m_left = node;
        if (parent == &m_header)
        {
            m_header.m_parent = node;
            m_header.m_right = node;
        }
        else if (parent == m_header.m_left)
            m_header.m_left = node;
    }
    else
    {
        parent->m_right = node;
        if (parent == m_header.m_right)
            m_header.m_right = node;
    }
    node->m_parent = parent;
    node->m_left = NULL;
    node->m_right = NULL;
    node->m_color = TreeNode::Color_Red;
    BalanceInserted(node);
}

void TreeRoot::BalanceInserted(TreeNode* node)
{
    TreeNode** pointer = &m_header.m_parent;
    TreeNode*& top = *pointer;
    while (node != top && node->m_parent->m_color == TreeNode::Color_Red)
    {
        TreeNode* parent = node->m_parent;
        if (parent == parent->m_parent->m_left)
        {
            TreeNode* uncle = GetRightSibling(parent);
            if (uncle && uncle->m_color == TreeNode::Color_Red)
            {
                parent->m_color = TreeNode::Color_Black;
                uncle->m_color = TreeNode::Color_Black;
                parent->m_parent->m_color = TreeNode::Color_Red;
                node = parent->m_parent;
            }
            else
            {
                if (node == parent->m_right)
                {
                    node = node->m_parent;
                    RotateLeft(node, top);
                    parent = node->m_parent;
                }
                parent->m_color = TreeNode::Color_Black;
                parent->m_parent->m_color = TreeNode::Color_Red;
                RotateRight(parent->m_parent, top);
            }
        }
        else
        {
            TreeNode* uncle = GetLeftSibling(parent);
            if (uncle && uncle->m_color == TreeNode::Color_Red)
            {
                parent->m_color = TreeNode::Color_Black;
                uncle->m_color = TreeNode::Color_Black;
                parent->m_parent->m_color = TreeNode::Color_Red;
                node = node->m_parent->m_parent;
            }
            else
            {
                if (node == parent->m_left)
                {
                    node = node->m_parent;
                    RotateRight(node, top);
                    parent = node->m_parent;
                }
                parent->m_color = TreeNode::Color_Black;
                parent->m_parent->m_color = TreeNode::Color_Red;
                RotateLeft(parent->m_parent, top);
            }
        }
    }
    top->m_color = TreeNode::Color_Black;
    ++m_count;
}

void TreeRoot::RotateLeft(TreeNode* node, TreeNode*& top)
{
    TreeNode* right = node->m_right;
    node->m_right = right->m_left;
    if (right->m_left)
        right->m_left->m_parent = node;
    right->m_parent = node->m_parent;
    if (node == top)
        top = right;
    else if (node == node->m_parent->m_left)
        node->m_parent->m_left = right;
    else
        node->m_parent->m_right = right;
    right->m_left = node;
    node->m_parent = right;
}

void TreeRoot::RotateRight(TreeNode* node, TreeNode*& top)
{
    TreeNode* left = node->m_left;
    node->m_left = left->m_right;
    if (left->m_right)
        left->m_right->m_parent = node;
    left->m_parent = node->m_parent;
    if (node == top)
        top = left;
    else if (node == node->m_parent->m_right)
        node->m_parent->m_right = left;
    else
        node->m_parent->m_left = left;
    left->m_right = node;
    node->m_parent = left;
}

// Takes a node out. The three references are the tree's top, first and last
// node
void TreeRoot::Remove(TreeNode* node, TreeNode*& top, TreeNode*& first, TreeNode*& last)
{
    TreeNode* removed = node;
    TreeNode* child;
    TreeNode* parent;
    if (removed->m_left == NULL)
        child = removed->m_right;
    else if (removed->m_right == NULL)
        child = removed->m_left;
    else
    {
        removed = removed->m_right;
        while (removed->m_left)
            removed = removed->m_left;
        child = removed->m_right;
    }

    if (removed != node)
    {
        // The next node takes the place of the one with two children
        node->m_left->m_parent = removed;
        removed->m_left = node->m_left;
        if (removed != node->m_right)
        {
            parent = removed->m_parent;
            if (child)
                child->m_parent = parent;
            parent->m_left = child;
            node->m_right->m_parent = removed;
            removed->m_right = node->m_right;
        }
        else
            parent = removed;
        if (top == node)
            top = removed;
        else if (node->m_parent->m_left == node)
            node->m_parent->m_left = removed;
        else
            node->m_parent->m_right = removed;
        removed->m_parent = node->m_parent;
        TreeNode::Color color = removed->m_color;
        removed->m_color = node->m_color;
        node->m_color = color;
        removed = node;
    }
    else
    {
        parent = removed->m_parent;
        if (child)
            child->m_parent = parent;
        if (top == node)
            top = child;
        else if (node->m_parent->m_left == node)
            node->m_parent->m_left = child;
        else
            node->m_parent->m_right = child;
        if (first == node)
        {
            if (node->m_right == NULL)
                first = node->m_parent;
            else
                first = GetFirst(child);
        }
        if (last == node)
        {
            if (node->m_left == NULL)
                last = node->m_parent;
            else
                last = GetLast(child);
        }
    }

    if (removed->m_color == TreeNode::Color_Black)
    {
        while (child != top && (child == NULL || child->m_color == TreeNode::Color_Black))
        {
            if (child == parent->m_left)
            {
                TreeNode* sibling = parent->m_right;
                if (sibling->m_color == TreeNode::Color_Red)
                {
                    sibling->m_color = TreeNode::Color_Black;
                    parent->m_color = TreeNode::Color_Red;
                    RotateLeft(parent, top);
                    sibling = parent->m_right;
                }
                if ((sibling->m_left == NULL || sibling->m_left->m_color == TreeNode::Color_Black) &&
                    (sibling->m_right == NULL || sibling->m_right->m_color == TreeNode::Color_Black))
                {
                    sibling->m_color = TreeNode::Color_Red;
                    child = parent;
                    parent = parent->m_parent;
                }
                else
                {
                    if (sibling->m_right == NULL || sibling->m_right->m_color == TreeNode::Color_Black)
                    {
                        if (sibling->m_left)
                            sibling->m_left->m_color = TreeNode::Color_Black;
                        sibling->m_color = TreeNode::Color_Red;
                        RotateRight(sibling, top);
                        sibling = parent->m_right;
                    }
                    sibling->m_color = parent->m_color;
                    parent->m_color = TreeNode::Color_Black;
                    if (sibling->m_right)
                        sibling->m_right->m_color = TreeNode::Color_Black;
                    RotateLeft(parent, top);
                    break;
                }
            }
            else
            {
                TreeNode* sibling = parent->m_left;
                if (sibling->m_color == TreeNode::Color_Red)
                {
                    sibling->m_color = TreeNode::Color_Black;
                    parent->m_color = TreeNode::Color_Red;
                    RotateRight(parent, top);
                    sibling = parent->m_left;
                }
                if ((sibling->m_right == NULL || sibling->m_right->m_color == TreeNode::Color_Black) &&
                    (sibling->m_left == NULL || sibling->m_left->m_color == TreeNode::Color_Black))
                {
                    sibling->m_color = TreeNode::Color_Red;
                    child = parent;
                    parent = parent->m_parent;
                }
                else
                {
                    if (sibling->m_left == NULL || sibling->m_left->m_color == TreeNode::Color_Black)
                    {
                        if (sibling->m_right)
                            sibling->m_right->m_color = TreeNode::Color_Black;
                        sibling->m_color = TreeNode::Color_Red;
                        RotateLeft(sibling, top);
                        sibling = parent->m_left;
                    }
                    sibling->m_color = parent->m_color;
                    parent->m_color = TreeNode::Color_Black;
                    if (sibling->m_left)
                        sibling->m_left->m_color = TreeNode::Color_Black;
                    RotateRight(parent, top);
                    break;
                }
            }
        }
        if (child)
            child->m_color = TreeNode::Color_Black;
    }
}

void TreeRoot::Reset()
{
    m_header.m_parent = NULL;
    m_header.m_left = &m_header;
    m_header.m_right = &m_header;
    m_header.m_color = TreeNode::Color_Red;
    m_count = 0;
}

bbool TreeRoot::IsEmpty() const { return m_count == 0; }

u32 TreeRoot::GetCount() const { return m_count; }

TreeNode* TreeRoot::GetLeftSibling(TreeNode* node) { return node->m_parent->m_left; }

TreeNode* TreeRoot::GetRightSibling(TreeNode* node) { return node->m_parent->m_right; }

TreeNode::TreeNode() : m_left(NULL), m_right(NULL), m_parent(NULL), m_color(Color_Black) {}

TreeNode::TreeNode(const TreeNode& x) : m_left(NULL), m_right(NULL), m_parent(NULL), m_color(x.m_color) {}

TreeNode* TreeRoot::GetFirst(TreeNode* node)
{
    if (node)
    {
        while (node->m_left)
            node = node->m_left;
    }
    return node;
}

TreeNode* TreeRoot::GetLast(TreeNode* node)
{
    if (node)
    {
        while (node->m_right)
            node = node->m_right;
    }
    return node;
}

TreeNode* TreeRoot::GetPrevious(TreeNode* node)
{
    TreeNode* previous;
    TreeNode* parent = node->m_parent;
    if (parent == NULL)
        return node;
    if (node->m_color == TreeNode::Color_Red && parent->m_parent == node)
        return node->m_right;
    if (node->m_left)
    {
        previous = node->m_left;
        while (previous->m_right)
            previous = previous->m_right;
        return previous;
    }
    while (node == parent->m_left)
    {
        node = parent;
        parent = parent->m_parent;
    }
    if (node->m_left != parent)
        node = parent;
    return node;
}

TreeNode* TreeRoot::GetNext(TreeNode* node)
{
    TreeNode* parent = node->m_parent;
    if (parent == NULL)
        return node;
    if (node->m_right)
    {
        node = node->m_right;
        while (node->m_left)
            node = node->m_left;
        return node;
    }
    while (node == parent->m_right)
    {
        node = parent;
        parent = parent->m_parent;
    }
    if (node->m_right != parent)
        node = parent;
    return node;
}

}  // namespace engine
