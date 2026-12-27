//This class is not in the public library. It is reconstructed from the game's
//code, and the names in it are guesses.

#include "mkvparser.hpp"

using namespace mkvparser;


ClusterCache::ClusterCache() :
    m_max_count(0)
{
}


ClusterCache::~ClusterCache()
{
    Clear();
}


void ClusterCache::Clear()
{
    clusters_t::iterator i = m_clusters.begin();
    const clusters_t::iterator j = m_clusters.end();

    for (; i != j; ++i)
        delete *i;

    m_clusters.clear();
}


ClusterCache::clusters_t::iterator ClusterCache::Insert(
    clusters_t::iterator pos,
    Cluster* const& pCluster)
{
    if (m_max_count != 0 && m_clusters.size() >= m_max_count)
        pos = MakeRoom(pos);

    return m_clusters.insert(pos, pCluster);
}


void ClusterCache::AddClient(ClusterCacheClient* pClient)
{
    m_clients.push_back(pClient);
}


void ClusterCache::RemoveClient(ClusterCacheClient* pClient)
{
    clients_t::iterator i = std::find(m_clients.begin(), m_clients.end(), pClient);

    if (i != m_clients.end())
        m_clients.erase(i);
}


//Removes the cluster that is furthest away, if every client allows it
ClusterCache::clusters_t::iterator ClusterCache::MakeRoom(clusters_t::iterator pos)
{
    if (!m_clusters.empty())
    {
        const size_t index = std::distance(m_clusters.begin(), pos);

        for (size_t i = 0; i < index; ++i)
        {
            if (TryRemove(i))
                return m_clusters.begin() + (index - 1);
        }

        for (size_t i = m_clusters.size() - 1; i > index; --i)
        {
            if (TryRemove(i))
                return m_clusters.begin() + index;
        }
    }

    return pos;
}


bool ClusterCache::TryRemove(size_t index)
{
    bool bRemove = true;

    clients_t::const_iterator i(m_clients.begin().base());
    const clients_t::const_iterator j(m_clients.end().base());

    for (; i != j; ++i)
        bRemove = bRemove && (*i)->CanRemove(m_clusters[index]);

    if (bRemove)
    {
        delete m_clusters[index];
        m_clusters.erase(m_clusters.begin() + index);
        return true;
    }

    return false;
}
