#include "MusicTreeNodeBlocks.h"

#include "MusicTreeBlock.h"

namespace engine {

void MusicTreeNodeBlocks::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicTreeNodeBlocks::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

MusicTreeNodeBlocks::MusicTreeNodeBlocks() : m_index(-1) {}

void MusicTreeNodeBlocks::DestroyInBlock()
{
    Super::DestroyInBlock();
    m_result.Free();
}

void MusicTreeNodeBlocks::Begin(const Vector<ActorInput>& inputs)
{
    m_blocks = m_nodes;
    for (u32 i = 0; i < m_blocks.size(); ++i)
    {
        MusicTreeBlock* block = DynamicCast<MusicTreeBlock>(m_blocks[i], MusicTreeBlock::c_id);
        if (block)
            block->Reset();
    }
    m_index = 0;
    SetBlock(inputs, 0);
}

void MusicTreeNodeBlocks::Collect(const Vector<ActorInput>& inputs, Vector<const BlendTreeNode<MusicTreeResult>*>& nodes) const
{
    if (m_index < m_blocks.size())
        m_blocks[m_index]->Collect(inputs, nodes);
    Super::Collect(inputs, nodes);
}

void MusicTreeNodeBlocks::MakeResult(f32 time, const Vector<ActorInput>& inputs, MusicTreeResult& result)
{
    m_result.Clear();
    if (m_index < m_blocks.size())
    {
        m_blocks[m_index]->MakeResult(time, inputs, m_result);
        if (m_result.m_isFinished)
        {
            if (m_result.m_isKept)
            {
                u32 next = m_index + 1;
                if (GetTemplate()->m_isLooped)
                    next %= m_blocks.size();
                SetBlock(inputs, next);
            }
            else
            {
                m_blocks.RemoveAt(m_index);
                if (GetTemplate()->m_isLooped && m_index >= m_blocks.size())
                    m_index = 0;
                SetBlock(inputs, m_index);
            }
        }
        result.Append(m_result, 0.0f, 0, 0);
        result.m_isFinished = m_index >= m_blocks.size();
    }
    else
        result.m_isFinished = 1;
    Super::MakeResult(time, inputs, result);
}

void MusicTreeNodeBlocks::SetBlock(const Vector<ActorInput>& inputs, u32 index)
{
    m_index = index;
    if (index < m_blocks.size() && m_blocks[index])
        m_blocks[index]->Begin(inputs);
}

bbool MusicTreeNodeBlocks::IsValid()
{
    bbool isPlayedOnce = 1;
    for (u32 i = 0; i < m_nodes.size(); ++i)
    {
        MusicTreeBlock* block = DynamicCast<MusicTreeBlock>(m_nodes[i], MusicTreeBlock::c_id);
        if (!block)
            return 0;
        if (!block->GetTemplate()->m_isPlayedOnce)
            isPlayedOnce = 0;
    }
    // There would be nothing to repeat
    if (isPlayedOnce && GetTemplate()->m_isLooped)
        return 0;
    return Super::IsValid();
}

void MusicTreeNodeBlocks_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicTreeNodeBlocks_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeU32(NULL, m_unk4C);
    serializer.SerializeS32(NULL, m_isLooped);
}

MusicTreeNodeBlocks_Template::MusicTreeNodeBlocks_Template() : m_unk4C(0), m_isLooped(1) {}

MusicTreeNodeBlocks_Template::~MusicTreeNodeBlocks_Template() {}

}  // namespace engine
