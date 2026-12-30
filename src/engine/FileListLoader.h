#ifndef ENGINE_FILE_LIST_LOADER_H
#define ENGINE_FILE_LIST_LOADER_H

#include "Path.h"
#include "String8.h"
#include "Vector.h"

namespace engine {

// Loads a file with a list of names. The loading itself does nothing in this version of the game
class FileListLoader {
public:
    FileListLoader() {}
    virtual ~FileListLoader() {}
    virtual void Unk0C() {}
    virtual void LoadIfExists(const Path& path);
    virtual void Load(const Path& path) {}

private:
    Vector<String8> m_names;
};

}  // namespace engine

#endif  // ENGINE_FILE_LIST_LOADER_H
