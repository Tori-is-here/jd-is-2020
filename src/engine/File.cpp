#include "File.h"
#include "Memory.h"

namespace engine {

static FileCallback s_callback;

bbool CallFileCallback(bbool result, u32 operation)
{
    if (s_callback)
        return s_callback(operation, result);
    return result;
}

FileCallback SetFileCallback(FileCallback callback)
{
    FileCallback old = s_callback;
    s_callback = callback;
    return old;
}

bbool ReadFile(BaseFile& file, const Path& path, void*& data, u32& size, u32 unk, u32 heaps)
{
    if (!file.Open(path, FileMode_Read, unk))
        return 0;

    size = file.GetSize();
    if (size) {
        size = (size + 0x1F) & ~0x1F;
        MemoryManager::Get()->PushHeaps(heaps);
        data = AllocateAligned(size, 0x20, MemoryId_File, 0);
        MemoryManager::Get()->PopHeaps();
        if (file.Read(data, size)) {
            file.Close();
            return 1;
        }
    }
    file.Close();
    return 0;
}

bbool WriteFile(BaseFile& file, const Path& path, const void* data, u32 size, u32 unk)
{
    if (!file.Open(path, FileMode_Create | FileMode_Write, unk))
        return 0;
    bbool result = file.Write(data, size);
    file.Close();
    return result;
}

}  // namespace engine
