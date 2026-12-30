#include "CameraFeed.h"

namespace engine {

void CameraFeed::AddUser(CameraFeedUser* user)
{
    if (++m_userCount == 1)
        Start();
}

void CameraFeed::RemoveUser(CameraFeedUser* user)
{
    if (--m_userCount == 0)
        Stop();
}

}  // namespace engine
