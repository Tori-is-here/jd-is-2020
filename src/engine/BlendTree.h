#ifndef ENGINE_BLEND_TREE_H
#define ENGINE_BLEND_TREE_H

#include "ActorInput.h"
#include "Map.h"
#include "ObjectFactory.h"
#include "Serializer.h"
#include "SmallVector.h"
#include "StringId.h"
#include "Template.h"
#include "Vector.h"

#include <stdio.h>

namespace engine {

template <class T>
class BlendTreeTemplate;
template <class T>
class BlendTreeNode;
template <class T>
class BlendTreeResult;
template <class T>
class BlendTreeBlock;
template <class T>
class BlendTreeTransition;
template <class T>
class BlendTreeBranch;
template <class T>
class BlendTree;
template <class T>
class BlendTree;
template <class T>
class BlendTreeNode;
template <class T>
class BlendTreeTransitionTemplate;

// What the nodes need when the tree is made
template <class T>
struct BlendTreeInitContext {
    BlendTreeInitContext(Vector<ActorInput>& inputs, bbool inBlock)
    {
        m_inBlock = inBlock;
        m_inputs = &inputs;
    }
    explicit BlendTreeInitContext(Vector<ActorInput>& inputs) : m_inputs(&inputs), m_inBlock(0) {}

    Vector<ActorInput>* m_inputs;
    bbool m_inBlock;  // the nodes aren't allocated one by one
    Map<StringId, BlendTreeNode<T>*>* m_nodes;
};

// What every result can do
template <class T>
class BlendTreeResultBase {
public:
    virtual ~BlendTreeResultBase() {}
    virtual void Append(T& x, f32 weight, bbool isMain, bbool isLargest) = 0;
    virtual void Add(const T& x) = 0;
};

// What a tree makes. The values are in the class T that is derived from this
template <class T>
class BlendTreeResult : public BlendTreeResultBase<T> {
public:
    virtual ~BlendTreeResult() {}

    // Starts with the room that it needs. There is this much of x. The other
    // values are only taken from the main one
    virtual void Append(T& x, f32 weight, bbool isMain, bbool isLargest)
    {
        u32 count = x.m_nodes.size();
        m_nodes.Reserve(count);
        for (u32 i = 0; i < count; ++i)
            m_nodes.push_back(x.m_nodes[i]);
    }
    virtual void Add(const T& x)
    {
        u32 count = x.m_nodes.size();
        for (u32 i = 0; i < count; ++i)
            m_nodes.push_back(x.m_nodes[i]);
    }
    virtual void Free()
    {
        m_nodes.Release();
    }
    virtual void Clear() { m_nodes.clear(); }

    Vector<const BlendTreeNode<T>*> m_nodes;  // the ones that made it
};

// The part of a node that is the same for all trees that were made from a file
template <class T>
class BlendTreeNodeTemplate : public TemplateObject {
public:
    typedef BlendTreeTransitionTemplate<T> Transition;

    static const u32 c_id = 0x61D64AC7;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return TemplateObject::IsClassId(id);
    }

    static const char* GetClassName();
    static const char* GetTypeName();
    static const char* MakeTypeName();

    BlendTreeNodeTemplate() : m_unk10(-1) {}
    virtual ~BlendTreeNodeTemplate() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return TemplateObject::IsClass(id);
    }
    // Puts itself into the map
    virtual void Load(Map<StringId, BlendTreeNodeTemplate*>& nodes);
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual BlendTreeNode<T>* CreateNode() const = 0;
    virtual void Unload();
    // How many nodes it can have under it
    virtual u32 GetMaxNodeCount() { return 0; }
    virtual void AddFrom(const Transition* x) { m_from.Add(x); }
    virtual void AddTo(const Transition* x) { m_to.Add(x); }

    const StringId& GetName() const { return m_name; }

    StringId m_name;
    u32 m_unk10;
    SmallVector<const Transition*, 1, 5> m_from;  // that start here
    SmallVector<const Transition*, 1, 5> m_to;    // that end here
};

// Something that makes a result, from others or by itself
template <class T>
class BlendTreeNode : public FactoryObject {
public:
    static const u32 c_id = 0xF7DC9A49;

    static bbool IsClassId(u32 id) { return id == c_id; }

    static const char* GetClassName();
    static const char* GetTypeName();
    static const char* MakeTypeName();

    BlendTreeNode() : m_template(NULL) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return id == c_id; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    // Makes the nodes under it
    virtual void Build(const BlendTreeNodeTemplate<T>* x);
    virtual void Init(BlendTreeInitContext<T>& context, const BlendTreeNodeTemplate<T>* x);
    // Instead of the destructor, if it wasn't allocated by itself
    virtual void DestroyInBlock() {}
    virtual void Start(typename T::Context& context) {}
    // Finds the nodes that are used now
    virtual void Collect(const Vector<ActorInput>& inputs, Vector<const BlendTreeNode*>& nodes) const { nodes.push_back(this); }
    virtual void MakeResult(f32 time, const Vector<ActorInput>& inputs, T& result);
    virtual void Begin(const Vector<ActorInput>& inputs) {}
    virtual void Unk3C() {}
    virtual bbool IsValid() { return 1; }

    const StringId& GetName() const;
    const BlendTreeNodeTemplate<T>* GetTemplate() const { return m_template; }

    const BlendTreeNodeTemplate<T>* m_template;
};

// From one of some nodes to another
template <class T>
class BlendTreeTransitionTemplate : public SharedTemplate {
public:
    static const u32 c_id = 0x5F47DD70;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return SharedTemplate::IsClassId(id);
    }

    static const char* GetTypeName();
    static const char* MakeTypeName();

    BlendTreeTransitionTemplate() : m_node(NULL), m_blend(0), m_blendBack(4), m_index(-1) {}
    virtual ~BlendTreeTransitionTemplate();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return SharedTemplate::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags)
    {
        serializer.BeginClass(sizeof(*this), 4);
        if (serializer.BeginItem(NULL, 0))
        {
            SerializeMembers(serializer, flags);
            serializer.EndObject();
        }
    }
    virtual void* Create() const { return NewObject<BlendTreeTransitionTemplate>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags)
    {
        serializer.Unk1C(BlendTreeTransitionTemplate::GetName());
        serializer.SerializeU32(NULL, m_blend);
        serializer.SerializeU32(NULL, m_blendBack);
        SerializeIds(serializer, m_from);
        SerializeIds(serializer, m_to);
        if (serializer.BeginCondition(flags, 0xC0))
            SerializeObject(serializer, m_node, NULL, flags);
        serializer.EndCondition();
    }
    virtual void Unload(bbool unk)
    {
        if (m_node)
            m_node->Unload();
    }

    static const char* GetName();

    Vector<StringId> m_from;  // names of nodes. If there are none, all
    Vector<StringId> m_to;
    BlendTreeNodeTemplate<T>* m_node;  // is used on the way
    u32 m_blend;                       // in frames
    u32 m_blendBack;                   // the same for its end
    u32 m_index;
};

// The transition of one tree
template <class T>
class BlendTreeTransition {
public:
    BlendTreeTransition() : m_template(NULL), m_node(NULL), m_inBlock(0) {}
    ~BlendTreeTransition();

    static const char* GetTypeName();
    static const char* MakeTypeName();
    static const char* GetName();

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    void Build(const BlendTreeTransitionTemplate<T>* x);
    void Init(BlendTreeInitContext<T>& context, const BlendTreeTransitionTemplate<T>* x);
    void Start(typename T::Context& context);
    void DestroyInBlock();
    bbool IsValid();
    u32 GetBlend() const;
    u32 GetBlendBack() const;

    const BlendTreeTransitionTemplate<T>* m_template;
    BlendTreeNode<T>* m_node;
    bbool m_inBlock;
};

template <class T>
class BlendTreeTemplate : public FactoryObject {
public:
    typedef BlendTreeNodeTemplate<T> Node;
    typedef BlendTreeTransitionTemplate<T> Transition;

    static const u32 c_id = 0x91616057;

    // A second tree whose result is added to the one of the first
    class Branch {
    public:
        static const char* GetTypeName();
        static const char* MakeTypeName();
        static const char* GetName();

        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

        Vector<Node*> m_nodes;
        Vector<Transition> m_transitions;
        Map<StringId, Node*> m_map;
    };

    static const char* GetName();

    BlendTreeTemplate();
    virtual ~BlendTreeTemplate();

    virtual bbool IsClass(u32 id) const { return id == c_id; }
    virtual u32 GetClassId() const { return c_id; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool Load(const Path& path);
    virtual void Unload();

    u32 GetNodeCount() const { return m_nodes.size(); }
    const Node* GetNode(u32 i) const { return m_nodes[i]; }

    Vector<Node*> m_nodes;
    Vector<Transition> m_transitions;
    Vector<Branch> m_branches;
    Map<StringId, Node*> m_map;
    ObjectFactory* m_oldFactory;
    ObjectFactory* m_factory;

private:
    // Finds the nodes of the transitions
    bbool LoadNodes(Vector<Node*>& nodes, Vector<Transition>& transitions, Map<StringId, Node*>& map, const Path& path);
    void UnloadNodes(Vector<Node*>& nodes, Map<StringId, Node*>& map);
};

// Mixes what its nodes make. One of them is the current one, and there can be
// another one while it changes
// A tree in the tree
template <class T>
class BlendTreeBranch {
public:
    typedef BlendTreeNode<T> Node;
    typedef BlendTreeTransition<T> Transition;
    typedef Vector<const Node*> UsedNodes;

    BlendTreeBranch() : m_old(NULL), m_transition(NULL), m_default(NULL), m_isStarted(0), m_blend(0) {}

    static const char* GetTypeName();
    static const char* MakeTypeName();
    static const char* GetName();

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    Vector<Node*> m_nodes;
    Vector<Transition> m_transitions;
    Map<StringId, Node*> m_map;
    UsedNodes m_used;
    Transition* m_old;
    Transition* m_transition;
    Transition* m_default;
    bbool m_isStarted;
    u32 m_blend;
    T m_result;
};

template <class T>
class BlendTree : public FactoryObject {
public:
    typedef BlendTreeNode<T> Node;
    typedef BlendTreeTransition<T> Transition;
    typedef BlendTreeNodeTemplate<T> NodeTemplate;
    typedef BlendTreeTransitionTemplate<T> TransitionTemplate;
    typedef Vector<const Node*> UsedNodes;

    static const u32 c_id = 0x3B47A4C6;

    typedef BlendTreeBranch<T> Branch;

    static const char* GetName();

    BlendTree();
    virtual ~BlendTree();

    virtual bbool IsClass(u32 id) const { return id == c_id; }
    virtual u32 GetClassId() const { return c_id; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) BlendTree; }
    virtual void Update(f32 time, const Vector<ActorInput>& inputs);
    virtual bbool IsValid();

    // Makes the nodes that the template describes
    void Build(const BlendTreeTemplate<T>* x);
    void Init(BlendTreeInitContext<T>& context, const BlendTreeTemplate<T>* x);
    void Start(typename T::Context& context);

    const StringId& GetNodeName(u32 i) const;
    const T& GetResult() const;
    void SetNode(const StringId& name);

    u32 GetNodeCount() const { return m_nodes.size(); }
    bbool IsChanging() const { return m_transition != NULL; }
    bbool IsNodeFinished() const { return m_nodeResult.m_isFinished; }
    bbool IsNodeLooped() const { return m_nodeResult.m_isLooped; }
    // Over how many frames the picture should change, or -1
    u32 GetBlend() const { return m_blend; }
    bbool HasNode(StringId name) { return FindNode(name) != NULL; }
    void SetRestart(bbool x) { m_restart = x; }
    void SetSkipTransition(bbool x) { m_skipTransition = x; }

protected:
    friend class BlendTreeBlock<T>;

    static StringId s_noName;

    Node* FindNode(const StringId& name);
    Node* FindNodeInline(const StringId& name)
    {
        if (name.IsValid())
        {
            const StringId* key = &name;
            typename Map<StringId, Node*>::Iterator node = m_map.Find(*key);
            if (node != m_map.GetEnd())
                return node->m_second;
        }
        return NULL;
    }
    void DestroyInBlock();
    void BuildNodes(Vector<Node*>& nodes, Vector<Transition>& transitions, const Vector<NodeTemplate*>& nodeTemplates, const Vector<TransitionTemplate>& transitionTemplates);
    void InitNodes(BlendTreeInitContext<T>& context, Vector<Node*>& nodes, Vector<Transition>& transitions, Map<StringId, Node*>& map, Transition*& defaultTransition, const Vector<NodeTemplate*>& nodeTemplates, const Vector<TransitionTemplate>& transitionTemplates);
    void StartNodes(typename T::Context& context, Vector<Node*>& nodes, Vector<Transition>& transitions);
    void DestroyNodesInBlock(Vector<Node*>& nodes, Vector<Transition>& transitions);
    bbool AreValid(Vector<Node*>& nodes, Vector<Transition>& transitions);
    virtual void UpdateTransition(f32 time, const Vector<ActorInput>& inputs, Transition*& transition, Transition*& old, Vector<Transition>& transitions, Node* node, u32& blend, T& result);
    void SetTransition(const TransitionTemplate* x, Transition*& transition, Vector<Transition>& transitions, Node* node);
    // Does nothing if the node is already the current one, except when it should start again
    void ChangeNode(Node* node, const Vector<ActorInput>& inputs)
    {
        if (node != m_current)
        {
            if (node)
            {
                m_current = node;
                if (m_current)
                    m_current->Begin(inputs);
                SetTransition(NULL, m_transition, m_transitions, m_current);
                return;
            }
        }
        RestartNode(inputs);
    }
    void RestartNode(const Vector<ActorInput>& inputs)
    {
        if (m_restart)
        {
            if (m_current)
                m_current->Begin(inputs);
        }
    }
    static void GetTransitionBlend(Transition*& transition, Transition*& old, u32& blend)
    {
        if (transition->GetBlend())
        {
            blend = transition->GetBlend();
            return;
        }
        if (old)
        {
            if (transition->GetBlendBack())
            {
                blend = transition->GetBlendBack();
                return;
            }
        }
        blend = 0;
    }
    // Finds the transition from the nodes that were used to the ones that are now
    void ChooseTransition(f32 time, const Vector<ActorInput>& inputs, const UsedNodes& old, const UsedNodes& now, Transition*& transition, u32& blend, Vector<Transition>& transitions, Transition* defaultTransition, Node* node);
    void UpdateBranch(f32 time, const Vector<ActorInput>& inputs, UsedNodes& used, Node* node, Vector<Transition>& transitions, Transition*& transition, Transition*& old, Transition* defaultTransition, u32& blend, T& result);

    const BlendTreeTemplate<T>* m_template;
    Vector<Node*> m_nodes;
    Map<StringId, Node*> m_map;
    Vector<Transition> m_transitions;
    Vector<Branch> m_branches;
    T m_nodeResult;
    T m_result;
    UsedNodes m_used;
    UsedNodes m_oldUsed;
    Node* m_current;
    Transition* m_old;
    Transition* m_transition;
    Transition* m_default;  // is used if there is no other
    StringId m_name;        // of the next node
    u32 m_blend;
    bbool m_restart;
    bbool m_skipTransition;
    bbool m_inBlock;
};

template <class T>
StringId BlendTree<T>::s_noName;

// ---------------------------------------------------------------------------
// BlendTreeTemplate

template <class T>
BlendTreeTemplate<T>::BlendTreeTemplate() : m_oldFactory(NULL), m_factory(NULL)
{
}

template <class T>
BlendTreeTemplate<T>::~BlendTreeTemplate()
{
    u32 count = m_nodes.size();
    for (u32 i = 0; i < count; ++i)
        delete m_nodes[i];
    u32 branchCount = m_branches.size();
    for (u32 i = 0; i < branchCount; ++i)
    {
        Branch& branch = m_branches[i];
        count = branch.m_nodes.size();
        for (u32 j = 0; j < count; ++j)
            delete branch.m_nodes[j];
    }
}

template <class T>
void BlendTreeTemplate<T>::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk1C(GetName());
    m_oldFactory = serializer.m_factory;
    serializer.m_factory = m_factory;
    SerializeObjects(serializer, m_nodes, m_factory, flags);
    SerializeVector(serializer, m_transitions, flags);
    SerializeVector(serializer, m_branches, flags);
    serializer.m_factory = m_oldFactory;
}

template <class T>
bbool BlendTreeTemplate<T>::Load(const Path& path)
{
    bbool result = LoadNodes(m_nodes, m_transitions, m_map, path);
    u32 count = m_branches.size();
    for (u32 i = 0; result && i < count; ++i)
    {
        Branch& branch = m_branches[i];
        result = LoadNodes(branch.m_nodes, branch.m_transitions, branch.m_map, path);
    }
    return result;
}

template <class T>
void BlendTreeTemplate<T>::Unload()
{
    UnloadNodes(m_nodes, m_map);
    u32 count = m_branches.size();
    for (u32 i = 0; i < count; ++i)
    {
        Branch& branch = m_branches[i];
        UnloadNodes(branch.m_nodes, branch.m_map);
    }
}

template <class T>
bbool BlendTreeTemplate<T>::LoadNodes(Vector<Node*>& nodes, Vector<Transition>& transitions, Map<StringId, Node*>& map, const Path& path)
{
    bbool result = 1;
    u32 count = nodes.size();
    for (u32 i = 0; i < count; ++i)
        nodes[i]->Load(map);
    u32 transitionCount = transitions.size();
    for (u32 i = 0; i < transitionCount; ++i)
    {
        Transition& transition = transitions[i];
        transition.m_index = i;
        u32 fromCount = transition.m_from.size();
        u32 toCount = transition.m_to.size();
        if (fromCount)
        {
            for (u32 j = 0; j < fromCount; ++j)
            {
                typename Map<StringId, Node*>::Iterator node = map.Find(transition.m_from[j]);
                if (node == map.GetEnd())
                    result = 0;
                else
                    node->m_second->AddFrom(&transition);
            }
        }
        if (toCount)
        {
            for (u32 j = 0; j < toCount; ++j)
            {
                typename Map<StringId, Node*>::Iterator node = map.Find(transition.m_to[j]);
                if (node == map.GetEnd())
                    result = 0;
                else
                    node->m_second->AddTo(&transition);
            }
        }
    }
    return result;
}

template <class T>
void BlendTreeTemplate<T>::UnloadNodes(Vector<Node*>& nodes, Map<StringId, Node*>& map)
{
    map.clear();
    u32 count = nodes.size();
    for (u32 i = 0; i < count; ++i)
        nodes[i]->Unload();
}

template <class T>
void BlendTreeTemplate<T>::Branch::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

template <class T>
void BlendTreeTemplate<T>::Branch::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk1C(GetName());
    SerializeObjects(serializer, m_nodes, NULL, flags);
    SerializeVector(serializer, m_transitions, flags);
}

// ---------------------------------------------------------------------------
// BlendTree

template <class T>
BlendTree<T>::BlendTree()
    : m_template(NULL),
      m_current(NULL),
      m_old(NULL),
      m_transition(NULL),
      m_default(NULL),
      m_blend(0),
      m_restart(0),
      m_skipTransition(0),
      m_inBlock(0)
{
}

template <class T>
BlendTree<T>::~BlendTree()
{
    if (!m_inBlock)
    {
        u32 count = m_nodes.size();
        for (u32 i = 0; i < count; ++i)
            delete m_nodes[i];
        u32 branchCount = m_branches.size();
        for (u32 i = 0; i < branchCount; ++i)
        {
            Branch& branch = m_branches[i];
            count = branch.m_nodes.size();
            for (u32 j = 0; j < count; ++j)
                delete branch.m_nodes[j];
        }
    }
    else
        DestroyInBlock();
}

template <class T>
void BlendTree<T>::Start(typename T::Context& context)
{
    StartNodes(context, m_nodes, m_transitions);
    u32 count = m_branches.size();
    for (u32 i = 0; i < count; ++i)
    {
        Branch& branch = m_branches[i];
        StartNodes(context, branch.m_nodes, branch.m_transitions);
    }
}

template <class T>
void BlendTree<T>::Init(BlendTreeInitContext<T>& context, const BlendTreeTemplate<T>* x)
{
    m_template = x;
    m_inBlock = context.m_inBlock;
    InitNodes(context, m_nodes, m_transitions, m_map, m_default, x->m_nodes, x->m_transitions);
    u32 i = 0;
    u32 count = u32(m_branches.size());
    if (count)
    {
        for (; i < count; ++i)
        {
            Branch& branch = m_branches[i];
            const typename BlendTreeTemplate<T>::Branch& branchTemplate = x->m_branches[i];
            InitNodes(context, branch.m_nodes, branch.m_transitions, branch.m_map, branch.m_default, branchTemplate.m_nodes, branchTemplate.m_transitions);
        }
    }
}

template <class T>
void BlendTree<T>::Build(const BlendTreeTemplate<T>* x)
{
    m_template = x;
    BuildNodes(m_nodes, m_transitions, x->m_nodes, x->m_transitions);
    u32 count = x->m_branches.size();
    m_branches.resize(count);
    for (u32 i = 0; i < count; ++i)
    {
        Branch& branch = m_branches[i];
        const typename BlendTreeTemplate<T>::Branch& branchTemplate = x->m_branches[i];
        branch.m_isStarted = 0;
        BuildNodes(branch.m_nodes, branch.m_transitions, branchTemplate.m_nodes, branchTemplate.m_transitions);
    }
}

template <class T>
void BlendTree<T>::SetNode(const StringId& name)
{
    m_name = name;
    if (m_current)
    {
        if (m_current->GetName().Get() != name.Get())
            m_restart = 1;
    }
}

template <class T>
void BlendTree<T>::Update(f32 time, const Vector<ActorInput>& inputs)
{
    if (m_name.IsValid())
    {
        Node* node = FindNode(m_name);
        m_name.Clear();
        ChangeNode(node, inputs);
    }
    else
        RestartNode(inputs);

    if (m_current)
    {
        m_restart = 0;
        m_blend = -1;
        m_old = m_transition;
        m_oldUsed.clear();
        m_oldUsed.swap(m_used);
        m_current->Collect(inputs, m_used);
        if (m_skipTransition)
        {
            m_transition = NULL;
            m_old = NULL;
            m_skipTransition = 0;
        }
        else
        {
            ChooseTransition(time, inputs, m_oldUsed, m_used, m_transition, m_blend, m_transitions, m_default, m_current);
            UpdateTransition(time, inputs, m_transition, m_old, m_transitions, m_current, m_blend, m_nodeResult);
        }
        if (!m_transition)
        {
            m_nodeResult.Clear();
            m_current->MakeResult(time, inputs, m_nodeResult);
        }
        m_result = m_nodeResult;
        u32 count = m_branches.size();
        for (u32 i = 0; i < count; ++i)
        {
            Branch& branch = m_branches[i];
            if (!branch.m_isStarted)
            {
                branch.m_nodes[0]->Begin(inputs);
                branch.m_isStarted = 1;
            }
            branch.m_old = branch.m_transition;
            UpdateBranch(time, inputs, branch.m_used, branch.m_nodes[0], branch.m_transitions, branch.m_transition, branch.m_old, branch.m_default, branch.m_blend, branch.m_result);
            m_result.Add(branch.m_result);
        }
    }
}

template <class T>
void BlendTree<T>::UpdateBranch(f32 time, const Vector<ActorInput>& inputs, UsedNodes& used, Node* node, Vector<Transition>& transitions, Transition*& transition, Transition*& old, Transition* defaultTransition, u32& blend, T& result)
{
    m_oldUsed.clear();
    m_oldUsed.swap(used);
    node->Collect(inputs, used);
    ChooseTransition(time, inputs, m_oldUsed, used, transition, blend, transitions, defaultTransition, node);
    UpdateTransition(time, inputs, transition, old, transitions, node, blend, result);
    if (!transition)
    {
        result.Clear();
        node->MakeResult(time, inputs, result);
    }
}

template <class T>
void BlendTree<T>::UpdateTransition(f32 time, const Vector<ActorInput>& inputs, Transition*& transition, Transition*& old, Vector<Transition>& transitions, Node* node, u32& blend, T& result)
{
    if (transition)
    {
        if (old != transition)
        {
            GetTransitionBlend(transition, old, blend);
            if (transition->m_node)
                transition->m_node->Begin(inputs);
            else
                SetTransition(NULL, transition, transitions, node);
        }
        if (transition)
        {
            result.Clear();
            transition->m_node->MakeResult(time, inputs, result);
        }
    }
    else if (old != transition)
        blend = 0;
}

template <class T>
void BlendTree<T>::SetTransition(const TransitionTemplate* x, Transition*& transition, Vector<Transition>& transitions, Node* node)
{
    if (transition)
    {
        if (transition->m_template == x)
            return;
    }
    if (x)
    {
        transition = &transitions[x->m_index];
        if (node)
            node->Unk3C();
    }
    else
        transition = NULL;
}

template <class T>
void BlendTree<T>::ChooseTransition(f32 time, const Vector<ActorInput>& inputs, const UsedNodes& old, const UsedNodes& now, Transition*& transition, u32& blend, Vector<Transition>& transitions, Transition* defaultTransition, Node* node)
{
    u32 oldCount = old.size();
    if (!oldCount)
        return;
    const NodeTemplate* x;
    bbool found = 0;
    u32 count = now.size();
    for (u32 i = 0; i < count; ++i)
    {
        const Node* used = now[i];
        for (u32 j = 0; j < oldCount; ++j)
        {
            if (old[j] == used)
            {
                found = 1;
                break;
            }
        }
        if (found)
            break;
        x = used->m_template;
        u32 toCount = x->m_to.GetSize();
        if (transition)
        {
            for (u32 j = 0; j < toCount; ++j)
            {
                if (x->m_to[j] == transition->m_template)
                {
                    found = 1;
                    break;
                }
            }
            if (found)
                break;
            SetTransition(NULL, transition, transitions, NULL);
        }
        blend = 0;
        for (u32 j = 0; j < toCount; ++j)
        {
            const TransitionTemplate* to = x->m_to[j];
            bbool isInside = 0;
            for (u32 k = 0; k < oldCount; ++k)
            {
                const NodeTemplate* oldTemplate = old[k]->m_template;
                u32 oldToCount = oldTemplate->m_to.GetSize();
                for (u32 l = 0; l < oldToCount; ++l)
                {
                    if (to == oldTemplate->m_to[l])
                    {
                        isInside = 1;
                        break;
                    }
                }
                if (isInside)
                    break;
                u32 oldFromCount = oldTemplate->m_from.GetSize();
                for (u32 l = 0; l < oldFromCount; ++l)
                {
                    if (to == oldTemplate->m_from[l])
                    {
                        SetTransition(to, transition, transitions, node);
                        found = 1;
                        break;
                    }
                }
                if (found)
                    break;
            }
            if (found)
                break;
            if (!isInside)
            {
                if (!to->m_from.size())
                {
                    SetTransition(to, transition, transitions, node);
                    found = 1;
                    break;
                }
            }
        }
        if (found)
            break;
    }
    if (!found)
    {
        if (defaultTransition)
            SetTransition(defaultTransition->m_template, transition, transitions, node);
    }
}

template <class T>
BlendTreeNode<T>* BlendTree<T>::FindNode(const StringId& name)
{
    return FindNodeInline(name);
}

template <class T>
void BlendTree<T>::StartNodes(typename T::Context& context, Vector<Node*>& nodes, Vector<Transition>& transitions)
{
    u32 count = nodes.size();
    for (u32 i = 0; i < count; ++i)
        nodes[i]->Start(context);
    u32 transitionCount = transitions.size();
    for (u32 i = 0; i < transitionCount; ++i)
        transitions[i].Start(context);
}

template <class T>
void BlendTree<T>::DestroyInBlock()
{
    DestroyNodesInBlock(m_nodes, m_transitions);
    u32 count = m_branches.size();
    for (u32 i = 0; i < count; ++i)
    {
        Branch& branch = m_branches[i];
        DestroyNodesInBlock(branch.m_nodes, branch.m_transitions);
    }
}

template <class T>
void BlendTree<T>::InitNodes(BlendTreeInitContext<T>& context, Vector<Node*>& nodes, Vector<Transition>& transitions, Map<StringId, Node*>& map, Transition*& defaultTransition, const Vector<NodeTemplate*>& nodeTemplates, const Vector<TransitionTemplate>& transitionTemplates)
{
    u32 count = nodes.size();
    u32 transitionCount = transitions.size();
    context.m_nodes = &map;
    for (u32 i = 0; i < count; ++i)
    {
        if (nodes[i])
            nodes[i]->Init(context, nodeTemplates[i]);
    }
    for (u32 i = 0; i < transitionCount; ++i)
    {
        Transition& transition = transitions[i];
        const TransitionTemplate& x = transitionTemplates[i];
        transition.Init(context, &x);
        if (!x.m_from.size())
        {
            if (!x.m_to.size())
                defaultTransition = &transition;
        }
    }
}

template <class T>
void BlendTree<T>::BuildNodes(Vector<Node*>& nodes, Vector<Transition>& transitions, const Vector<NodeTemplate*>& nodeTemplates, const Vector<TransitionTemplate>& transitionTemplates)
{
    u32 count = nodeTemplates.size();
    u32 transitionCount = transitionTemplates.size();
    nodes.resize(count);
    transitions.resize(transitionCount);
    for (u32 i = 0; i < count; ++i)
    {
        const NodeTemplate* x = nodeTemplates[i];
        Node* node = x->CreateNode();
        node->Build(x);
        nodes[i] = node;
    }
    for (u32 i = 0; i < transitionCount; ++i)
        transitions[i].Build(&transitionTemplates[i]);
}

template <class T>
bbool BlendTree<T>::IsValid()
{
    if (!AreValid(m_nodes, m_transitions))
        return 0;
    u32 count = m_branches.size();
    for (u32 i = 0; i < count; ++i)
    {
        Branch& branch = m_branches[i];
        if (!AreValid(branch.m_nodes, branch.m_transitions))
            return 0;
    }
    return 1;
}

template <class T>
void BlendTree<T>::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk1C(GetName());
    SerializeObjects(serializer, m_nodes, NULL, flags);
    SerializeVector(serializer, m_transitions, flags);
    SerializeVector(serializer, m_branches, flags);
}

template <class T>
void BlendTree<T>::DestroyNodesInBlock(Vector<Node*>& nodes, Vector<Transition>& transitions)
{
    u32 count = nodes.size();
    u32 transitionCount = transitions.size();
    for (u32 i = 0; i < count; ++i)
    {
        if (nodes[i])
            nodes[i]->DestroyInBlock();
    }
    for (u32 i = 0; i < transitionCount; ++i)
        transitions[i].DestroyInBlock();
}

template <class T>
bbool BlendTree<T>::AreValid(Vector<Node*>& nodes, Vector<Transition>& transitions)
{
    u32 count = nodes.size();
    for (u32 i = 0; i < count; ++i)
    {
        if (!nodes[i]->IsValid())
            return 0;
    }
    u32 transitionCount = transitions.size();
    for (u32 i = 0; i < transitionCount; ++i)
    {
        if (!transitions[i].IsValid())
            return 0;
    }
    return 1;
}

template <class T>
const StringId& BlendTree<T>::GetNodeName(u32 i) const
{
    if (i < m_nodes.size())
        return m_nodes[i]->GetName();
    return s_noName;
}

template <class T>
const T& BlendTree<T>::GetResult() const { return m_result; }

template <class T>
void BlendTreeBranch<T>::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

template <class T>
void BlendTreeBranch<T>::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk1C(GetName());
    SerializeObjects(serializer, m_nodes, NULL, flags);
    SerializeVector(serializer, m_transitions, flags);
}

// ---------------------------------------------------------------------------
// BlendTreeTransition and BlendTreeNode

template <class T>
void BlendTreeTransition<T>::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

template <class T>
void BlendTreeTransition<T>::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk1C(GetName());
    SerializeObject(serializer, m_node, NULL, flags);
}

template <class T>
void BlendTreeTransition<T>::Build(const BlendTreeTransitionTemplate<T>* x)
{
    m_template = x;
    if (x)
    {
        if (x->m_node)
        {
            m_node = x->m_node->CreateNode();
            m_node->Build(x->m_node);
        }
    }
}

template <class T>
void BlendTreeTransition<T>::Init(BlendTreeInitContext<T>& context, const BlendTreeTransitionTemplate<T>* x)
{
    m_template = x;
    m_inBlock = context.m_inBlock;
    if (m_node)
        m_node->Init(context, x->m_node);
}

template <class T>
void BlendTreeTransition<T>::Start(typename T::Context& context)
{
    if (m_node)
        m_node->Start(context);
}

template <class T>
void BlendTreeTransition<T>::DestroyInBlock()
{
    if (m_node)
        m_node->DestroyInBlock();
}

template <class T>
bbool BlendTreeTransition<T>::IsValid()
{
    if (m_node)
    {
        if (!m_node->IsValid())
            return 0;
    }
    return 1;
}

template <class T>
BlendTreeTransitionTemplate<T>::~BlendTreeTransitionTemplate()
{
    delete m_node;
    m_node = NULL;
}

template <class T>
BlendTreeTransition<T>::~BlendTreeTransition()
{
    if (!m_inBlock)
    {
        delete m_node;
        m_node = NULL;
    }
}

template <class T>
u32 BlendTreeTransition<T>::GetBlend() const { return m_template->m_blend; }

template <class T>
u32 BlendTreeTransition<T>::GetBlendBack() const { return m_template->m_blendBack; }

template <class T>
void BlendTreeNode<T>::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk1C(GetClassName());
}

template <class T>
void BlendTreeNode<T>::Build(const BlendTreeNodeTemplate<T>* x)
{
    m_template = x;
}

template <class T>
void BlendTreeNode<T>::Init(BlendTreeInitContext<T>& context, const BlendTreeNodeTemplate<T>* x)
{
    m_template = x;
    const StringId& name = x->GetName();
    if (name.IsValid())
        (*context.m_nodes)[name] = this;
}

template <class T>
void BlendTreeNode<T>::MakeResult(f32 time, const Vector<ActorInput>& inputs, T& result)
{
    result.m_nodes.push_back(this);
}

template <class T>
void BlendTreeNodeTemplate<T>::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk1C(GetClassName());
    serializer.SerializeId(NULL, m_name);
}

template <class T>
void BlendTreeNodeTemplate<T>::Load(Map<StringId, BlendTreeNodeTemplate*>& nodes)
{
    if (m_name.IsValid())
        nodes[m_name] = this;
}

template <class T>
void BlendTreeNodeTemplate<T>::Unload()
{
    m_from.SetCapacity(0);
    m_to.SetCapacity(0);
}

template <class T>
const StringId& BlendTreeNode<T>::GetName() const { return m_template->GetName(); }

// ---------------------------------------------------------------------------
// The names are left out of this version

#define BLEND_TREE_NAME(Class)                              \
    template <class T>                                      \
    const char* Class::GetName()                            \
    {                                                       \
        return NULL;                                        \
    }

#define BLEND_TREE_TYPE_NAME(Class)                         \
    template <class T>                                      \
    const char* Class::GetTypeName()                        \
    {                                                       \
        return MakeTypeName();                              \
    }                                                       \
    template <class T>                                      \
    const char* Class::MakeTypeName()                       \
    {                                                       \
        static char s_name[0x100];                          \
        snprintf(s_name, sizeof(s_name), "%s<T>", NULL);    \
        return s_name;                                      \
    }

BLEND_TREE_NAME(BlendTree<T>)
BLEND_TREE_NAME(BlendTreeBranch<T>)
BLEND_TREE_NAME(BlendTreeTemplate<T>)
BLEND_TREE_NAME(BlendTreeTemplate<T>::Branch)
BLEND_TREE_NAME(BlendTreeTransition<T>)
BLEND_TREE_NAME(BlendTreeTransitionTemplate<T>)

template <class T>
const char* BlendTreeNode<T>::GetClassName()
{
    return NULL;
}

template <class T>
const char* BlendTreeNodeTemplate<T>::GetClassName()
{
    return NULL;
}

BLEND_TREE_TYPE_NAME(BlendTreeBranch<T>)
BLEND_TREE_TYPE_NAME(BlendTreeTemplate<T>::Branch)
BLEND_TREE_TYPE_NAME(BlendTreeTransition<T>)
BLEND_TREE_TYPE_NAME(BlendTreeTransitionTemplate<T>)
BLEND_TREE_TYPE_NAME(BlendTreeNode<T>)
BLEND_TREE_TYPE_NAME(BlendTreeNodeTemplate<T>)

#undef BLEND_TREE_NAME
#undef BLEND_TREE_TYPE_NAME

}  // namespace engine

#endif  // ENGINE_BLEND_TREE_H
