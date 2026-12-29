#include "FileListLoader.h"

#include "Engine.h"

namespace engine {

void FileListLoader::LoadIfExists(const Path& path)
{
    if (GetFileServer()->Exists(path))
        Load(path);
}

FileListLoader::~FileListLoader() {}

}  // namespace engine
