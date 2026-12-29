#include "Pack.h"

namespace engine {

static Pack s_pack;
Pack* g_pack = &s_pack;

// "directory/"
static inline bbool IsDirectoryName(const char* name)
{
    u32 length = name ? strlen(name) : 0;
    bbool result = length && length <= 31;
    return result && strchr(name, '/') == name + length - 1;
}

// "directory/file"
static inline bbool IsFileName(const char* name)
{
    u32 length = name ? strlen(name) : 0;
    bbool result = length && length <= 95;
    if (result)
    {
        const char* slash = strchr(name, '/');
        const char* end = name + length;
        result = slash && slash != name && slash != end - 1;
        result = result && slash - name <= 95u && end - slash + 1 <= 63u;
    }
    return result;
}

inline Pack::Pack() : m_storage(NULL) {}

Pack::~Pack() {}

u32 Pack::GetStoredSize()
{
    return PackStorage::GetStoredSize();
}

bbool Pack::Open()
{
    if (!m_storage)
    {
        m_storage = static_cast<PackStorage*>(AllocateAligned(sizeof(PackStorage), 32, MemoryId_File, 0));
        new (m_storage) PackStorage;
    }
    return m_storage->Open();
}

void Pack::Close()
{
    if (m_storage)
    {
        m_storage->Close();
        m_storage->~PackStorage();
        FreeAligned(m_storage);
        m_storage = NULL;
    }
}

bbool Pack::IsOpen() const
{
    return m_storage && m_storage->IsOpen();
}

bbool Pack::GetEntry(const char* name, PackEntry& entry) const
{
    if (IsDirectoryName(name))
    {
        Directory directory;
        bbool result = m_storage->GetDirectory(name, directory.m_directory);
        result = result && GetEntry(directory, entry);
        return result;
    }
    if (IsFileName(name))
    {
        const PackedFile* file = NULL;
        return m_storage->FindFile(name, file) && GetEntry(file, entry);
    }
    return 0;
}

bbool Pack::GetEntry(const PackedFile* file, PackEntry& entry) const
{
    bool result = file != NULL;
    if (result)
    {
        strncpy(entry.m_name, file->m_name, sizeof(entry.m_name));
        entry.m_name[sizeof(entry.m_name) - 1] = '\0';
        entry.m_size = file->m_size;
        entry.m_isDirectory = 0;
    }
    return result;
}

bbool Pack::GetEntry(Directory directory, PackEntry& entry) const
{
    bool result = directory.m_directory != NULL;
    if (result)
    {
        strncpy(entry.m_name, directory.m_directory->m_name, sizeof(entry.m_name));
        entry.m_name[sizeof(entry.m_name) - 1] = '\0';
        entry.m_size = 0;
        entry.m_isDirectory = 1;
    }
    return result;
}

bbool Pack::CreateDirectory(const char* name)
{
    bbool result = IsDirectoryName(name);
    result = result && m_storage->CreateDirectory(name);
    return result;
}

bbool Pack::OpenDirectory(const char* name, Directory& directory) const
{
    bbool result = IsDirectoryName(name);
    result = result ? result : name && strlen(name) == 0;
    result = result && m_storage->GetDirectory(name, directory.m_directory);
    directory.m_index = 0;
    return result;
}

inline bbool Pack::NextFile(bbool isValid, Directory& directory, const PackedFile*& file) const
{
    bool result = isValid;
    const PackedDirectory* from = directory.m_directory;
    if (result)
    {
        while (directory.m_index < PackedDirectory::c_maxFiles && from->m_files[directory.m_index] == 0xFFFF)
            ++directory.m_index;
        result = m_storage->GetFile(from->GetFile(directory.m_index), file);
    }
    return result;
}

bbool Pack::ReadDirectory(Directory& directory, PackEntry& entry) const
{
    bbool isValid = directory.m_directory != NULL;
    bool result;
    if (isValid && m_storage->GetRoot() != directory.m_directory)
    {
        const PackedFile* file = NULL;
        result = NextFile(isValid, directory, file);
        if (result)
            result = GetEntry(file, entry);
    }
    else
    {
        Directory next;
        bbool hasNext = isValid && m_storage->NextDirectory(directory.m_index, next.m_directory);
        result = hasNext;
        if (result)
            result = GetEntry(next, entry);
    }
    return result && ++directory.m_index;
}

bbool Pack::CloseDirectory(Directory& directory) const
{
    directory.m_directory = NULL;
    directory.m_index = 0;
    return 1;
}

bbool Pack::DeleteDirectory(const char* name)
{
    bbool result = IsDirectoryName(name);
    result = result && m_storage->DeleteDirectory(name);
    return result;
}

bbool Pack::Open(const char* name, u32 mode, PackedFile*& file)
{
    return IsFileName(name) && m_storage->OpenFile(name, mode, file);
}

bbool Pack::Read(void* data, u32 size, u32 position, const PackedFile* file, u32& done)
{
    return file && m_storage->ReadFile(data, size, position, file, done);
}

bbool Pack::Write(const void* data, u32 size, u32 position, PackedFile* file, u32& done)
{
    return file && m_storage->WriteFile(data, size, position, file, done);
}

bbool Pack::Close(PackedFile*& file)
{
    bbool result = file && m_storage->CloseFile(file);
    if (result)
        file = NULL;
    return result;
}

bbool Pack::Delete(const char* name)
{
    return IsFileName(name) && m_storage->DeleteFile(name);
}

}  // namespace engine
