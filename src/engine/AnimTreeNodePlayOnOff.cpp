#include "AnimTreeNodePlayOnOff.h"

// The functions that make and read objects call their larger helpers
#pragma inline_max_size(400)

namespace engine {

void AnimTreeNodePlayOnOff::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimTreeNodePlayOnOff::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeObject(serializer, m_on, NULL, flags);
    SerializeObject(serializer, m_off, NULL, flags);
    SerializeMember(serializer, m_toOff, flags);
    SerializeMember(serializer, m_toOn, flags);
    SerializeVector(serializer, m_criteria, flags);
}

AnimTreeNodePlayOnOff::AnimTreeNodePlayOnOff() : m_on(NULL), m_off(NULL), m_state(State_Off), m_inBlock(0) {}

AnimTreeNodePlayOnOff::~AnimTreeNodePlayOnOff()
{
    if (!m_inBlock)
    {
        delete m_on;
        m_on = NULL;
        delete m_off;
        m_off = NULL;
    }
}

void AnimTreeNodePlayOnOff::Build(const BlendTreeNodeTemplate<AnimTreeResult>* x)
{
    Super::Build(x);
    if (GetTemplate()->m_on)
    {
        m_on = GetTemplate()->m_on->CreateNode();
        m_on->Build(GetTemplate()->m_on);
    }
    if (GetTemplate()->m_off)
    {
        m_off = GetTemplate()->m_off->CreateNode();
        m_off->Build(GetTemplate()->m_off);
    }
    m_toOff.Build(&GetTemplate()->m_toOff);
    m_toOn.Build(&GetTemplate()->m_toOn);
    m_criteria.resize(GetTemplate()->m_criteria.size());
}

void AnimTreeNodePlayOnOff::Init(BlendTreeInitContext<AnimTreeResult>& context, const BlendTreeNodeTemplate<AnimTreeResult>* x)
{
    Super::Init(context, x);
    m_inBlock = context.m_inBlock;
    const Vector<InputCriterionTemplate>& criteria = GetTemplate()->m_criteria;
    for (u32 i = 0; i < criteria.size(); ++i)
        m_criteria[i].Init(criteria[i], *context.m_inputs);
    if (m_on)
        m_on->Init(context, GetTemplate()->m_on);
    if (m_off)
        m_off->Init(context, GetTemplate()->m_off);
    m_toOff.Init(context, &GetTemplate()->m_toOff);
    m_toOn.Init(context, &GetTemplate()->m_toOn);
}

void AnimTreeNodePlayOnOff::DestroyInBlock()
{
    m_result.Free();
}

void AnimTreeNodePlayOnOff::Start(AnimTreeResult::Context& context)
{
    if (m_on)
        m_on->Start(context);
    if (m_off)
        m_off->Start(context);
    m_toOff.Start(context);
    m_toOn.Start(context);
}

void AnimTreeNodePlayOnOff::Collect(const Vector<ActorInput>& inputs, Vector<const BlendTreeNode<AnimTreeResult>*>& nodes) const
{
    State wanted = GetWantedState(inputs);
    if (wanted != m_state)
    {
        if (wanted == State_On)
        {
            switch (m_state)
            {
                case State_Off:
                case State_ToOn:
                    m_toOn.Collect(inputs, nodes);
                    break;
                case State_ToOff:
                    m_toOff.Collect(inputs, nodes);
                    break;
            }
        }
        else
        {
            switch (m_state)
            {
                case State_ToOff:
                case State_On:
                    m_toOff.Collect(inputs, nodes);
                    break;
                case State_ToOn:
                    m_toOn.Collect(inputs, nodes);
                    break;
            }
        }
    }
    else
    {
        switch (m_state)
        {
            case State_On:
                if (m_on)
                    m_on->Collect(inputs, nodes);
                break;
            case State_Off:
                if (m_off)
                    m_off->Collect(inputs, nodes);
                break;
            case State_ToOn:
                m_toOn.Collect(inputs, nodes);
                break;
            case State_ToOff:
                m_toOff.Collect(inputs, nodes);
                break;
        }
    }
    Super::Collect(inputs, nodes);
}

void AnimTreeNodePlayOnOff::MakeResult(f32 time, const Vector<ActorInput>& inputs, AnimTreeResult& result)
{
    Super::MakeResult(time, inputs, result);
    UpdateState(inputs);
    m_result.Clear();
    UpdateNodes(time, inputs, m_result);
    result.Append(m_result, 1.0f, 1, 1);
}

void AnimTreeNodePlayOnOff::UpdateState(const Vector<ActorInput>& inputs)
{
    State wanted = GetWantedState(inputs);
    if (wanted != m_state)
    {
        if (wanted == State_On)
        {
            switch (m_state)
            {
                case State_Off:
                    m_toOn.SetReversed(0);
                    m_toOn.Begin(inputs);
                    m_state = State_ToOn;
                    break;
                case State_ToOff:
                    if (!m_toOff.IsReversed())
                        m_toOff.SetReversed(1);
                    break;
                case State_ToOn:
                    if (m_toOn.IsReversed())
                        m_toOn.SetReversed(0);
                    break;
            }
        }
        else
        {
            switch (m_state)
            {
                case State_On:
                    m_toOff.SetReversed(0);
                    m_toOff.Begin(inputs);
                    m_state = State_ToOff;
                    break;
                case State_ToOff:
                    if (m_toOff.IsReversed())
                        m_toOff.SetReversed(0);
                    break;
                case State_ToOn:
                    if (!m_toOn.IsReversed())
                        m_toOn.SetReversed(1);
                    break;
            }
        }
    }
}

void AnimTreeNodePlayOnOff::UpdateNodes(f32 time, const Vector<ActorInput>& inputs, AnimTreeResult& result)
{
    switch (m_state)
    {
        case State_On:
            if (m_on)
                m_on->MakeResult(time, inputs, result);
            break;
        case State_Off:
            if (m_off)
                m_off->MakeResult(time, inputs, result);
            break;
        case State_ToOn:
            m_toOn.MakeResult(time, inputs, result);
            if (result.m_isFinished)
            {
                if (m_toOn.IsReversed())
                {
                    m_state = State_Off;
                    if (m_off)
                        m_off->Begin(inputs);
                }
                else
                {
                    m_state = State_On;
                    if (m_on)
                        m_on->Begin(inputs);
                }
            }
            break;
        case State_ToOff:
            m_toOff.MakeResult(time, inputs, result);
            if (result.m_isFinished)
            {
                if (m_toOff.IsReversed())
                {
                    m_state = State_On;
                    if (m_on)
                        m_on->Begin(inputs);
                }
                else
                {
                    m_state = State_Off;
                    if (m_off)
                        m_off->Begin(inputs);
                }
            }
            break;
    }
}

void AnimTreeNodePlayOnOff::Begin(const Vector<ActorInput>& inputs)
{
    m_state = GetWantedState(inputs);
    if (m_state == State_Off)
    {
        if (m_off)
            m_off->Begin(inputs);
    }
    else
    {
        if (m_on)
            m_on->Begin(inputs);
    }
}

AnimTreeNodePlayOnOff::State AnimTreeNodePlayOnOff::GetWantedState(const Vector<ActorInput>& inputs) const
{
    return InputCriterion::AreMet(m_criteria, inputs) ? State_On : State_Off;
}

void AnimTreeNodePlayOnOff_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimTreeNodePlayOnOff_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeObject(serializer, m_on, NULL, flags);
    SerializeObject(serializer, m_off, NULL, flags);
    SerializeMember(serializer, m_toOn, flags);
    SerializeMember(serializer, m_toOff, flags);
    SerializeVector(serializer, m_criteria, flags);
}

AnimTreeNodePlayOnOff_Template::AnimTreeNodePlayOnOff_Template() : m_on(NULL), m_off(NULL) {}

AnimTreeNodePlayOnOff_Template::~AnimTreeNodePlayOnOff_Template()
{
    delete m_on;
    m_on = NULL;
    delete m_off;
    m_off = NULL;
}

void AnimTreeNodePlayOnOff_Template::Unload()
{
    Super::Unload();
    if (m_on)
        m_on->Unload();
    if (m_off)
        m_off->Unload();
}

}  // namespace engine
