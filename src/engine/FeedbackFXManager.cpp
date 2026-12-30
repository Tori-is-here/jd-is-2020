#include "FeedbackFXManager.h"

#include "Engine.h"
#include "ResourceManager.h"
#include "SerializeMap.h"

#include <stdio.h>

namespace engine {

void Feedback::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Feedback::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeId(NULL, m_unk4);
    serializer.SerializeS32(NULL, m_unk8);
    serializer.SerializeS32(NULL, m_unkC);
    serializer.SerializeS32(NULL, m_unk10);
    serializer.SerializeS32(NULL, m_unk18);
    serializer.SerializeS32(NULL, m_unk1C);
    serializer.SerializeS32(NULL, m_unk20);
    serializer.SerializeId(NULL, m_unk24);
    serializer.BeginEnum(NULL, m_unk2C);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(0, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(1, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(2, NULL);
    serializer.EndEnum();
    SerializeIds(serializer, m_sounds);
    SerializeIds(serializer, m_effects);
    serializer.BeginEnum(NULL, m_unk48);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(0, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(1, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(2, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(3, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(4, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(5, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(6, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(7, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(8, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(9, NULL);
    serializer.EndEnum();
    serializer.SerializeId(NULL, m_unk4C);
    serializer.SerializeId(NULL, m_unk50);
    serializer.SerializeId(NULL, m_actorName);
}

void Feedback::UpdateFlags()
{
    m_flags = 0;
    for (u32 i = 0; i < m_sounds.size(); ++i)
    {
        if (m_sounds[i].IsValid())
        {
            m_flags |= Flag_Sounds;
            break;
        }
    }
    for (u32 i = 0; i < m_effects.size(); ++i)
    {
        if (m_effects[i].IsValid())
        {
            m_flags |= Flag_Effects;
            break;
        }
    }
    if (m_unk4C.IsValid())
        m_flags |= Flag_Unk8;
    if (m_unk50.IsValid())
        m_flags |= Flag_Unk10;
}

void Feedbacks::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Feedbacks::SerializeMembers(Serializer& serializer, u32 flags) { SerializeMap(serializer, *this, flags); }

void MaterialFeedbacks::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MaterialFeedbacks::SerializeMembers(Serializer& serializer, u32 flags) { SerializeMap(serializer, *this, flags); }

void FeedbackFXManager_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeVector(serializer, m_descriptors, flags);
    SerializeMap(serializer, m_feedbacks, flags);
    SerializeVector(serializer, m_aliases, flags);
}

const char* FeedbackFXManager_Template::Alias::GetTypeName()
{
    static char s_name[0x100];
    snprintf(s_name, sizeof(s_name), "%s.%s", NULL, NULL);
    return s_name;
}

void FeedbackFXManager_Template::Alias::Serialize(Serializer& serializer, u32 flags)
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

void FeedbackFXManager_Template::Alias::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeId(NULL, m_name);
    serializer.SerializeId(NULL, m_other);
}

FeedbackFXManager_Template::~FeedbackFXManager_Template() {}

FeedbackFXManager::FeedbackFXManager() : m_template(NULL)
{
    m_slots.resize(c_slots);
    m_defaultMaterial = GetHash("DefaultMaterial");
    m_defaultActor = GetHash("DefaultActor");
}

FeedbackFXManager::~FeedbackFXManager()
{
    ResourceManager* resources = g_engine.m_resources;
    if (resources && m_template)
        resources->ReleaseTemplate(m_template->GetPath(), ObjectReference());
    m_actorActions.clear();
    m_materialActions.clear();
    m_actorFeedbacks.clear();
    m_feedbacks.clear();
    m_unk0.clear();
    m_uses.clear();
}

void FeedbackFXManager::Init()
{
    Path path = GetUnk300()->m_paths.Find("feedbacks");
    if (!path.IsDefault())
    {
        m_template = g_engine.m_resources->GetTemplate<FeedbackFXManager_Template>(path, ObjectReference());
        if (m_template)
        {
            m_feedbacks = m_template->m_feedbacks;
            const Vector<FeedbackFXManager_Template::Alias>& aliases = m_template->m_aliases;
            for (u32 i = 0; i < aliases.size(); ++i)
                m_aliases[aliases[i].m_name] = aliases[i].m_other;
        }
    }
    Refresh();
}

void FeedbackFXManager::LoadMaterials(const Vector<StringId>& actors, Vector<SerializedMaterial*>& materials)
{
    u32 i = 0;
    if (actors.size() - 1 == 0)
        return;
    for (; i < actors.size() - 1; ++i)
    {
        Map<StringId, Vector<Feedback*> >::Iterator found = m_actorFeedbacks.Find(actors[i]);
        if (found != m_actorFeedbacks.GetEnd())
        {
            for (Vector<Feedback*>::Iterator j = found->m_second.begin(); j != found->m_second.end(); ++j)
                LoadMaterials(*j, materials);
        }
    }
}

void FeedbackFXManager::ReleaseMaterials(const Vector<StringId>& actors)
{
    u32 i = 0;
    if (actors.size() - 1 == 0)
        return;
    for (; i < actors.size() - 1; ++i)
    {
        Map<StringId, Vector<Feedback*> >::Iterator found = m_actorFeedbacks.Find(actors[i]);
        if (found != m_actorFeedbacks.GetEnd())
        {
            for (Vector<Feedback*>::Iterator j = found->m_second.begin(); j != found->m_second.end(); ++j)
                ReleaseMaterials(*j);
        }
    }
}

static inline bbool Has(const Vector<StringId>& names, const StringId& name)
{
    bbool found = 0;
    u32 count = names.size();
    for (u32 i = 0; i < count && !found; ++i)
    {
        if (names[i] == name)
            found = 1;
    }
    return found;
}

bbool FeedbackFXManager::Contains(const StringId& actor, const StringId& action, const StringId& material)
{
    if (actor.Get() == StringId::c_invalid.Get() || action == StringId::c_invalid ||
        material.Get() == StringId::c_invalid.Get())
        return 0;
    Map<StringId, Vector<StringId> >::Iterator i = m_actorActions.Find(actor);
    if (i != m_actorActions.GetEnd())
    {
        Map<StringId, Vector<StringId> >::Iterator j = m_materialActions.Find(material);
        if (j != m_materialActions.GetEnd())
        {
            bbool actorHasIt = Has(i->m_second, action);
            bbool materialHasIt = Has(j->m_second, action);
            return actorHasIt && materialHasIt;
        }
    }
    return 0;
}

Feedback* FeedbackFXManager::Find(const Vector<StringId>& actors, const StringId& action, const Vector<StringId>& materials)
{
    Feedback* feedback = NULL;
    if (actors.size() != 0 && materials.size() != 0)
    {
        u32 actorCount = actors.size() - 1;
        u32 materialCount = materials.size() - 1;
        for (u32 i = 0; i < materialCount && !feedback; ++i)
        {
            for (u32 j = 0; j < actorCount && !feedback; ++j)
            {
                if (Contains(actors[actorCount - 1 - j], action, materials[materialCount - 1 - i]))
                    feedback = Find(actors[actorCount - 1 - j], action, materials[materialCount - 1 - i]);
            }
        }
        const StringId& defaultActor = actors[actors.size() - 1];
        const StringId& defaultMaterial = materials[materials.size() - 1];
        for (u32 i = 0; i < actorCount && !feedback; ++i)
        {
            if (Contains(actors[actorCount - 1 - i], action, defaultMaterial))
                feedback = Find(actors[actorCount - 1 - i], action, defaultMaterial);
        }
        for (u32 i = 0; i < materialCount && !feedback; ++i)
        {
            if (Contains(defaultActor, action, materials[materialCount - 1 - i]))
                feedback = Find(defaultActor, action, materials[materialCount - 1 - i]);
        }
        if (!feedback)
        {
            if (Contains(defaultActor, action, defaultMaterial))
                feedback = Find(defaultActor, action, defaultMaterial);
        }
    }
    return feedback;
}

Feedback* FeedbackFXManager::Find(const StringId& actor, const StringId& action, const StringId& material)
{
    MaterialFeedbacks* materials = m_feedbacks.FindValue(actor);
    Feedbacks* feedbacks = materials ? materials->FindValue(material) : NULL;
    return feedbacks ? feedbacks->FindValue(action) : NULL;
}

FxDescriptorReference* FeedbackFXManager::GetDescriptor(Actor* actor, FxDescriptor* descriptor)
{
    if (!actor || !descriptor)
        return NULL;
    for (u32 i = 0; i < m_slots.size(); ++i)
    {
        if (m_slots[i].m_isFree)
        {
            m_slots[i].m_isFree = 0;
            m_slots[i].m_actor = actor;
            m_slots[i].m_descriptor.Set(descriptor);
            return &m_slots[i].m_descriptor;
        }
    }
    return NULL;
}

void FeedbackFXManager::ReleaseDescriptor(Actor* actor, FxDescriptorReference* descriptor)
{
    for (u32 i = 0; i < m_slots.size(); ++i)
    {
        Slot& slot = m_slots[i];
        if (!slot.m_isFree && slot.m_actor == actor && ((descriptor && &slot.m_descriptor == descriptor) || !descriptor))
            Release(i);
    }
}

void FeedbackFXManager::Release(u32 slot)
{
    m_slots[slot].m_isFree = 1;
    m_slots[slot].m_actor = NULL;
    m_slots[slot].m_descriptor.Reset();
}

void FeedbackFXManager::Refresh()
{
    m_unk0.clear();
    m_uses.clear();
    if (m_template)
    {
        u32 count = m_template->m_descriptors.size();
        for (u32 i = 0; i != count; ++i)
        {
            const StringId& name = m_template->m_descriptors[i].m_name;
            if (name.IsValid())
            {
                Use& use = m_uses[name];
                use.m_users = 0;
                use.m_index = i;
            }
        }
    }
    AddFeedbacks();
}

void FeedbackFXManager::AddFeedbacks()
{
    MaterialFeedbacks* materials;
    Feedbacks* feedbacks;
    for (ActorFeedbacks::Iterator i = m_feedbacks.GetBegin(); i != m_feedbacks.GetEnd(); ++i)
    {
        Vector<StringId>& actorActions = m_actorActions.Get(i->m_first);
        materials = &i->m_second;
        for (MaterialFeedbacks::Iterator j = materials->GetBegin(); j != materials->GetEnd(); ++j)
        {
            Vector<StringId>& materialActions = m_materialActions.Get(j->m_first);
            feedbacks = &j->m_second;
            for (Feedbacks::Iterator k = feedbacks->GetBegin(); k != feedbacks->GetEnd(); ++k)
            {
                bbool actorHasIt = 0;
                for (u32 n = 0; n < actorActions.size(); ++n)
                {
                    if (actorActions[n] == k->m_first)
                    {
                        actorHasIt = 1;
                        break;
                    }
                }
                if (!actorHasIt)
                    actorActions.push_back(k->m_first);
                bbool materialHasIt = 0;
                for (u32 n = 0; n < materialActions.size(); ++n)
                {
                    if (materialActions[n] == k->m_first)
                    {
                        materialHasIt = 1;
                        break;
                    }
                }
                if (!materialHasIt)
                    materialActions.push_back(k->m_first);
                Feedback& feedback = k->m_second;
                feedback.UpdateFlags();
                Add(&feedback);
            }
        }
    }
}

void FeedbackFXManager::Add(Feedback* feedback)
{
    if (feedback && feedback->GetActorName().IsValid())
    {
        Map<StringId, Vector<Feedback*> >::Iterator i = m_actorFeedbacks.Find(feedback->GetActorName());
        bbool found = 0;
        if (i != m_actorFeedbacks.GetEnd())
        {
            // This doesn't end when it is found
            for (u32 j = 0; j < i->m_second.size() || found; ++j)
            {
                if (i->m_second[j] == feedback)
                    found = 1;
            }
        }
        if (!found)
            m_actorFeedbacks.Get(feedback->GetActorName()).push_back(feedback);
    }
}

void FeedbackFXManager::FindDescriptors(const Vector<StringId>& actors, Vector<FxDescriptor*>& descriptors)
{
    u32 i = 0;
    if (actors.size() - 1 == 0)
        return;
    for (; i < actors.size() - 1; ++i)
    {
        Map<StringId, Vector<Feedback*> >::Iterator found = m_actorFeedbacks.Find(actors[i]);
        if (found != m_actorFeedbacks.GetEnd())
        {
            for (Vector<Feedback*>::Iterator j = found->m_second.begin(); j != found->m_second.end(); ++j)
            {
                Feedback* feedback = *j;
                for (u32 k = 0; k < feedback->GetEffects().size(); ++k)
                {
                    FxDescriptor* descriptor = AddUser(feedback->GetEffects()[k]);
                    if (descriptor)
                        descriptors.push_back(descriptor);
                }
            }
        }
    }
}

void FeedbackFXManager::ReleaseDescriptors(const Vector<StringId>& actors)
{
    u32 i = 0;
    if (actors.size() - 1 == 0)
        return;
    for (; i < actors.size() - 1; ++i)
    {
        Map<StringId, Vector<Feedback*> >::Iterator found = m_actorFeedbacks.Find(actors[i]);
        if (found != m_actorFeedbacks.GetEnd())
        {
            for (Vector<Feedback*>::Iterator j = found->m_second.begin(); j != found->m_second.end(); ++j)
            {
                Feedback* feedback = *j;
                for (u32 k = 0; k < feedback->GetEffects().size(); ++k)
                    RemoveUser(feedback->GetEffects()[k]);
            }
        }
    }
}

void FeedbackFXManager::LoadMaterials(Feedback* feedback, Vector<SerializedMaterial*>& materials)
{
    for (u32 i = 0; i < feedback->GetEffects().size(); ++i)
    {
        FxDescriptor* descriptor = AddUser(feedback->GetEffects()[i]);
        if (descriptor)
            materials.push_back(&descriptor->m_material);
    }
}

void FeedbackFXManager::ReleaseMaterials(Feedback* feedback)
{
    for (u32 i = 0; i < feedback->GetEffects().size(); ++i)
        RemoveUser(feedback->GetEffects()[i]);
}

const StringId& FeedbackFXManager::FindAlias(const Vector<StringId>& names)
{
    u32 count = names.size() - 1;
    for (u32 i = 0; i < count; ++i)
    {
        const StringId& other = GetAlias(names[count - i - 1]);
        if (other.IsValid())
            return other;
    }
    return StringId::c_invalid;
}

const StringId& FeedbackFXManager::GetAlias(const StringId& name)
{
    Map<StringId, StringId>::Iterator i = m_aliases.Find(name);
    if (i != m_aliases.GetEnd())
        return i->m_second;
    return StringId::c_invalid;
}

FxDescriptor* FeedbackFXManager::FindDescriptor(const StringId& name)
{
    Map<StringId, Use>::Iterator i = m_uses.Find(name);
    if (i != m_uses.GetEnd())
        return &m_template->m_descriptors[i->m_second.m_index];
    return NULL;
}

FxDescriptor* FeedbackFXManager::AddUser(const StringId& name)
{
    Map<StringId, Use>::Iterator i = m_uses.Find(name);
    if (i != m_uses.GetEnd())
    {
        ++i->m_second.m_users;
        if (i->m_second.m_users == 1)
            m_template->m_descriptors[i->m_second.m_index].m_material.Load(NULL);
        return &m_template->m_descriptors[i->m_second.m_index];
    }
    return NULL;
}

void FeedbackFXManager::RemoveUser(const StringId& name)
{
    Map<StringId, Use>::Iterator i = m_uses.Find(name);
    if (i != m_uses.GetEnd())
    {
        --i->m_second.m_users;
        if (i->m_second.m_users == 0)
            m_template->m_descriptors[i->m_second.m_index].m_material.Unload(NULL);
    }
}

}  // namespace engine