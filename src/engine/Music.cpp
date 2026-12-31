#include "MusicTree.h"
#include "Actor.h"
#include "Engine.h"
#include "MusicComponent.h"
#include "MusicPartResource.h"
#include "ResourceSet.h"

namespace engine {

Music::Music() : m_treeTemplate(NULL), m_tree(NULL), m_template(NULL), m_actorTemplate(NULL), m_id(-1) { m_markers.clear(); }

Music::~Music()
{
    Release();
    delete m_tree;
    m_tree = NULL;
}

static inline TextureReference LoadPart(ResourceSet* resources, const Path& path)
{
    return resources->Load(ResourceType_MusicPart, path);
}

void Music::Init(Actor* actor, const MusicComponent_Template* x)
{
    m_actorTemplate = actor->GetTemplate();
    g_engine.m_resources->GetTemplate<ActorTemplate>(actor->GetTemplatePath(), ObjectReference());
    m_template = x;
    m_treeTemplate = &x->GetTree();
    m_id = m_treeTemplate->m_music;
    ResourceSet* resources = actor->GetResources();
    for (u32 i = 0; i < x->GetParts().size(); ++i)
    {
        MusicPart_Template part = x->GetParts()[i];
        TextureReference resource = LoadPart(resources, part.m_path);
        if (resource.Get())
        {
            reinterpret_cast<MusicPartResource*>(resource.Get())->SetPart(part);
            GetResources()->AddUser(resource);
            GetResources()->StartLoading(resource);
            m_parts.push_back(resource);
        }
    }
    m_inputs.resize(u32(x->GetInputs().size()));
    for (u32 i = 0; i < m_inputs.size(); ++i)
    {
        ActorInput& input = m_inputs[i];
        input.Init(x->GetInputs()[i]);
    }
    BlendTreeInitContext<MusicTreeResult> context(m_inputs);
    m_tree = new (MemoryId_Sound) MusicTree;
    m_tree->Build(m_treeTemplate);
    m_tree->Init(context, m_treeTemplate);
}

void Music::Release()
{
    for (u32 i = 0; i < m_parts.size(); ++i)
    {
        TextureReference part = m_parts[i];
        if (part.Get())
        {
            GetResources()->StopLoading(part);
            GetResources()->ReleaseReference(part);
        }
    }
    m_parts.clear();
    if (m_actorTemplate)
        g_engine.m_resources->ReleaseTemplate(m_actorTemplate->GetPath(), ObjectReference());
    m_template = NULL;
    m_treeTemplate = NULL;
    m_id = -1;
    m_actorTemplate = NULL;
}

MusicPartResource* Music::FindPart(const StringId& name)
{
    for (u32 i = 0; i < m_parts.size(); ++i)
    {
        MusicPartResource* part = reinterpret_cast<MusicPartResource*>(m_parts[i].Get());
        if (part && part->GetName() == name)
            return part;
    }
    return NULL;
}

void Music::Start()
{
    f32 rate;
    f32 start = 0.0f;
    for (u32 i = 0; i < m_parts.size(); ++i)
    {
        MusicPartResource* part = reinterpret_cast<MusicPartResource*>(m_parts[i].Get());
        if (part && part->IsLoaded())
        {
            MusicPartResource::Markers& markers = part->GetMarkers();
            rate = part->GetSampleRate();
            for (MusicPartResource::Markers::Iterator marker = markers.GetBegin(); marker != markers.GetEnd(); ++marker)
            {
                StringId name = marker->m_second;
                f32 time = marker->m_first;
                time += start;
                m_markers.InsertInPlace(MusicPartResource::Markers::Value(time, name));
            }
            // Only that of the last part
            start = part->GetSampleCount() / rate;
        }
    }
}

}  // namespace engine
