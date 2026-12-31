#ifndef ENGINE_BLEND_TREE_NODE_CHOOSE_BRANCH_H
#define ENGINE_BLEND_TREE_NODE_CHOOSE_BRANCH_H

#include "ActorInput.h"
#include "BlendTreeNodeBlend.h"
#include "FloatMath.h"

namespace engine {

template <class T>
class BlendTreeNodeChooseBranch_Template;

template <class T>
class BlendTreeNodeChooseBranch;

// Each of its nodes has criteria. The first one that meets them is used
template <class T>
class BlendTreeNodeChooseBranch : public BlendTreeNodeBlend<T> {
public:
    typedef BlendTreeNodeBlend<T> Super;

    static const u32 c_id = 0xA91EE61E;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    class Branch {
    public:
        Branch() : m_from(0.0f), m_to(0.0f), m_weight(0.0f) {}

        static const char* GetTypeName();
        static const char* GetClassName();

        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

        f32 m_from;  // the weight when the node was chosen
        f32 m_to;
        f32 m_weight;
        Vector<InputCriterion> m_criteria;
    };

    static const char* GetClassName();

    BlendTreeNodeChooseBranch() : m_time(0.0f), m_index(-1), m_largest(0) {}

    virtual u32 GetClassId() const;
    virtual bbool IsClass(u32 id) const;
    virtual void Serialize(Serializer& serializer, u32 flags)
    {
        serializer.BeginClass(sizeof(*this), 4);
        if (serializer.BeginItem(NULL, 0))
        {
            this->SerializeMembers(serializer, flags);
            serializer.EndObject();
        }
    }
    virtual void* Create() const { return NewObject<BlendTreeNodeChooseBranch<T> >(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ~BlendTreeNodeChooseBranch();
    virtual void Build(const BlendTreeNodeTemplate<T>* x);
    virtual void Init(BlendTreeInitContext<T>& context, const BlendTreeNodeTemplate<T>* x);
    virtual void DestroyInBlock()
    {
        Super::DestroyInBlock();
        m_result.Free();
    }
    virtual void Collect(const Vector<ActorInput>& inputs, Vector<const BlendTreeNode<T>*>& nodes) const;
    virtual void MakeResult(f32 time, const Vector<ActorInput>& inputs, T& result);
    virtual void Begin(const Vector<ActorInput>& inputs);
    virtual void Unk3C();
    void SetNode(const Vector<ActorInput>& inputs, u32 index, bbool isInstant);
    // Moves the weights and adds the results of the nodes
    virtual void Update(f32 time, const Vector<ActorInput>& inputs, T& result);
    virtual void Choose(const Vector<ActorInput>& inputs, bbool isInstant);

protected:
    const BlendTreeNodeChooseBranch_Template<T>* GetTemplate() const;
    void UpdateNode(f32 time, u32 index, const Vector<ActorInput>& inputs, T& result);
    void UpdateWeights(f32 time);

    f32 m_time;     // until only the chosen node is left
    u32 m_index;    // the chosen node, or -1
    u32 m_largest;  // the node with the largest weight
    Vector<Branch> m_branches;
    T m_result;  // of one node
};

template <class T>
class BlendTreeNodeChooseBranch_Template : public BlendTreeNodeBlend_Template<T> {
public:
    typedef BlendTreeNodeBlend_Template<T> Super;

    static const u32 c_id = 0x9627D8B1;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    class Branch {
    public:
        static const char* GetTypeName();
        static const char* GetClassName();

        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

        Vector<InputCriterionTemplate> m_criteria;
    };

    static const char* GetClassName();

    BlendTreeNodeChooseBranch_Template() : m_duration(0.0f), m_first(-1), m_isOnlyChosenMoved(0) {}
    virtual ~BlendTreeNodeChooseBranch_Template() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags)
    {
        serializer.BeginClass(sizeof(*this), 4);
        if (serializer.BeginItem(NULL, 0))
        {
            this->SerializeMembers(serializer, flags);
            serializer.EndObject();
        }
    }
    virtual void* Create() const { return NewObject<BlendTreeNodeChooseBranch_Template<T> >(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual BlendTreeNode<T>* CreateNode() const;

    f32 m_duration;  // of the way from one node to another
    u32 m_first;     // the node at the beginning. If this is -1, it is chosen
    Vector<Branch> m_branches;
    bbool m_isOnlyChosenMoved;  // the others stop
};

template <class T>
inline const BlendTreeNodeChooseBranch_Template<T>* BlendTreeNodeChooseBranch<T>::GetTemplate() const
{
    return static_cast<const BlendTreeNodeChooseBranch_Template<T>*>(this->m_template);
}

template <class T>
void BlendTreeNodeChooseBranch_Template<T>::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk1C(GetClassName());
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeF32(NULL, m_duration);
    serializer.SerializeU32(NULL, m_first);
    SerializeVector(serializer, m_branches, flags);
    serializer.SerializeS32(NULL, m_isOnlyChosenMoved);
}

template <class T>
u32 BlendTreeNodeChooseBranch<T>::GetClassId() const
{
    return c_id;
}

template <class T>
bbool BlendTreeNodeChooseBranch<T>::IsClass(u32 id) const
{
    if (id == c_id)
        return 1;
    return Super::IsClass(id);
}

template <class T>
BlendTreeNodeChooseBranch<T>::~BlendTreeNodeChooseBranch()
{
}

template <class T>
void BlendTreeNodeChooseBranch<T>::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk1C(GetClassName());
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeVector(serializer, m_branches, flags);
}

template <class T>
void BlendTreeNodeChooseBranch<T>::Build(const BlendTreeNodeTemplate<T>* x)
{
    Super::Build(x);
    if (this->m_nodes.size() != m_branches.size())
        m_branches.resize(this->m_nodes.size());
    const BlendTreeNodeChooseBranch_Template<T>* source = GetTemplate();
    typename Vector<typename BlendTreeNodeChooseBranch_Template<T>::Branch>::Iterator j = source->m_branches.First();
    typename Vector<Branch>::Iterator i = m_branches.begin();
    for (; i != m_branches.end() && j != source->m_branches.Last(); ++i, ++j)
    {
        Branch& branch = *i;
        branch.m_criteria.resize(j->m_criteria.size());
    }
}

template <class T>
void BlendTreeNodeChooseBranch<T>::Init(BlendTreeInitContext<T>& context, const BlendTreeNodeTemplate<T>* x)
{
    Super::Init(context, x);
    const BlendTreeNodeChooseBranch_Template<T>* source = GetTemplate();
    typename Vector<typename BlendTreeNodeChooseBranch_Template<T>::Branch>::Iterator j = source->m_branches.First();
    typename Vector<Branch>::Iterator i = m_branches.begin();
    for (; i != m_branches.end() && j != source->m_branches.Last(); ++i, ++j)
    {
        for (u32 k = 0; k < j->m_criteria.size(); ++k)
        {
            const InputCriterionTemplate& criterion = j->m_criteria[k];
            i->m_criteria[k].Init(criterion, *context.m_inputs);
        }
        i->m_weight = 0.0f;
        i->m_from = 0.0f;
    }
}

template <class T>
void BlendTreeNodeChooseBranch<T>::Collect(const Vector<ActorInput>& inputs, Vector<const BlendTreeNode<T>*>& nodes) const
{
    const bbool& isChosenOnce = GetTemplate()->m_isChosenOnce;
    const u32& chosen = m_index;
    if (isChosenOnce && chosen != -1)
    {
        this->m_nodes[chosen]->Collect(inputs, nodes);
    }
    else
    {
        const Branch* i = m_branches.begin();
        u32 index = 0;
        for (; i != m_branches.end(); ++i, ++index)
        {
            if (InputCriterion::AreMet(i->m_criteria, inputs))
            {
                this->m_nodes[index]->Collect(inputs, nodes);
                break;
            }
        }
    }
    Super::Collect(inputs, nodes);
}

template <class T>
void BlendTreeNodeChooseBranch<T>::MakeResult(f32 time, const Vector<ActorInput>& inputs, T& result)
{
    if (!GetTemplate()->m_isChosenOnce)
        Choose(inputs, 0);
    Update(time, inputs, result);
    Super::MakeResult(time, inputs, result);
}

template <class T>
void BlendTreeNodeChooseBranch<T>::Begin(const Vector<ActorInput>& inputs)
{
    if (GetTemplate()->m_first == -1)
        Choose(inputs, 1);
    else
        SetNode(inputs, GetTemplate()->m_first, 1);
}

template <class T>
void BlendTreeNodeChooseBranch<T>::Unk3C()
{
    if (m_index != -1)
    {
        if (m_index < this->m_nodes.size())
        {
            if (this->m_nodes[m_index])
                this->m_nodes[m_index]->Unk3C();
        }
    }
}

template <class T>
void BlendTreeNodeChooseBranch<T>::SetNode(const Vector<ActorInput>& inputs, u32 index, bbool isInstant)
{
    if (m_index == index)
    {
        if (!isInstant)
            return;
    }
    {
        u32 count = this->m_nodes.size();
        for (u32 i = 0; i < count; ++i)
        {
            Branch& branch = m_branches[i];
            if (i == index)
            {
                branch.m_to = 1.0f;
                const f32& duration = GetTemplate()->m_duration;
                if (!duration || isInstant)
                    branch.m_weight = 1.0f;
                else
                    branch.m_from = branch.m_weight;
            }
            else
            {
                branch.m_to = 0.0f;
                const f32& duration = GetTemplate()->m_duration;
                if (!duration || isInstant)
                    branch.m_weight = 0.0f;
                else
                    branch.m_from = branch.m_weight;
            }
        }
        m_index = index;
        m_time = isInstant ? 0.0f : GetTemplate()->m_duration;
        if (this->m_nodes[index])
            this->m_nodes[index]->Begin(inputs);
    }
}

template <class T>
void BlendTreeNodeChooseBranch<T>::Update(f32 time, const Vector<ActorInput>& inputs, T& result)
{
    if (m_time)
        UpdateWeights(time);
    else
        m_largest = m_index;
    const f32& left = m_time;
    const u32& index = m_index;
    if (!left && index != -1)
    {
        UpdateNode(time, index, inputs, result);
    }
    else
    {
        u32 count = this->m_nodes.size();
        for (u32 i = 0; i < count; ++i)
            UpdateNode(time, i, inputs, result);
    }
}

template <class T>
void BlendTreeNodeChooseBranch<T>::Choose(const Vector<ActorInput>& inputs, bbool isInstant)
{
    u32 index = 0;
    for (typename Vector<Branch>::Iterator i = m_branches.begin(); i != m_branches.end(); ++i, ++index)
    {
        if (InputCriterion::AreMet(i->m_criteria, inputs))
        {
            SetNode(inputs, index, isInstant);
            break;
        }
    }
}

template <class T>
void BlendTreeNodeChooseBranch<T>::UpdateNode(f32 time, u32 index, const Vector<ActorInput>& inputs, T& result)
{
    Branch& branch = m_branches[index];
    const f32& weight = branch.m_weight;
    if (weight != 0.0f)
    {
        const u32& chosen = m_index;
        bbool isMain = weight && (index == chosen || weight == 1.0f);
        bbool isLargest = index == m_largest;
        BlendTreeNode<T>* node = this->m_nodes[index];
        const bbool& isOnlyChosen = GetTemplate()->m_isOnlyChosenMoved;
        f32 nodeTime;
        if (!isOnlyChosen || chosen == index)
            nodeTime = time;
        else
            nodeTime = 0.0f;
        m_result.Clear();
        node->MakeResult(nodeTime, inputs, m_result);
        result.Append(m_result, weight, isMain, isLargest);
    }
}

template <class T>
void BlendTreeNodeChooseBranch<T>::UpdateWeights(f32 time)
{
    m_time = LimitBelow(m_time - time, 0.0f);
    f32 duration = GetTemplate()->m_duration;
    f32 position = 1.0f - m_time / duration;
    f32 largest = 0.0f;
    u32 index = 0;
    for (typename Vector<Branch>::Iterator i = m_branches.begin(); i != m_branches.end(); ++i, ++index)
    {
        i->m_weight = Mix(i->m_from, i->m_to, position);
        if (i->m_weight > largest)
        {
            m_largest = index;
            largest = i->m_weight;
        }
    }
}

template <class T>
BlendTreeNode<T>* BlendTreeNodeChooseBranch_Template<T>::CreateNode() const
{
    return new (MemoryId_Thread) BlendTreeNodeChooseBranch<T>;
}

template <class T>
void BlendTreeNodeChooseBranch<T>::Branch::Serialize(Serializer& serializer, u32 flags)
{
    serializer.Unk14(NULL, 0);
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
    serializer.Unk18(NULL, 0);
}

template <class T>
void BlendTreeNodeChooseBranch_Template<T>::Branch::Serialize(Serializer& serializer, u32 flags)
{
    serializer.Unk14(NULL, 0);
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
    serializer.Unk18(NULL, 0);
}

template <class T>
void BlendTreeNodeChooseBranch<T>::Branch::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeVector(serializer, m_criteria, flags);
}

template <class T>
void BlendTreeNodeChooseBranch_Template<T>::Branch::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeVector(serializer, m_criteria, flags);
}

template <class T>
const char* BlendTreeNodeChooseBranch<T>::GetClassName()
{
    return NULL;
}

template <class T>
const char* BlendTreeNodeChooseBranch_Template<T>::GetClassName()
{
    return NULL;
}

template <class T>
const char* BlendTreeNodeChooseBranch<T>::Branch::GetTypeName()
{
    return NULL;
}

template <class T>
const char* BlendTreeNodeChooseBranch_Template<T>::Branch::GetTypeName()
{
    return NULL;
}

}  // namespace engine

#endif  // ENGINE_BLEND_TREE_NODE_CHOOSE_BRANCH_H
