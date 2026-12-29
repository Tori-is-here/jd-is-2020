#include "Archive.h"

namespace engine {

// Whether data has this version. If the archive is written, it is added
bbool SerializeVersion(Archive& archive, u32 version)
{
    u32 saved = version;
    archive.Serialize(saved);
    return saved == version;
}

u32 GetDataVersion() { return 0x4905D; }

}  // namespace engine
