#include "PackStorage.h"

namespace engine {

static const char* const s_fileName = "/ps.bin";
const u16 PackedDirectory::c_noFile = 0xFFFF;
static const u32 c_directorySize = 0x10000;
const u32 PackStorage::c_writeSize;

inline void PackedDirectory::Clear()
{
    std::fill(m_name, m_name + sizeof(m_name), 0);
    std::fill_n(m_files, static_cast<int>(c_maxFiles), c_noFile);
}

inline PackedDirectory::PackedDirectory()
{
    Clear();
}

// Only when it has no files
inline bbool PackedDirectory::Reset()
{
    bbool result = std::count(m_files, m_files + c_maxFiles, c_noFile) == c_maxFiles;
    if (result)
    {
        Clear();
        result = 1;
    }
    return result;
}

inline bbool PackedDirectory::SetName(const char* name)
{
    bbool isFree = m_name[0] == '\0';
    strncpy(m_name, name, sizeof(m_name));
    m_name[sizeof(m_name) - 1] = '\0';
    return isFree;
}

inline bbool PackedDirectory::Add(u16 file)
{
    u16* i = std::find(m_files, m_files + c_maxFiles, c_noFile);
    if (i != m_files + c_maxFiles)
        *i = file;
    return i != m_files + c_maxFiles;
}

inline bbool PackedDirectory::Remove(u16 file)
{
    u16* i = std::find(m_files, m_files + c_maxFiles, file);
    if (i != m_files + c_maxFiles)
        *i = 0xFFFF;
    return i != m_files + c_maxFiles;
}

inline bbool PackedFile::Create(const char* name, u32 offset, u32 capacity, u8 directory)
{
    bbool result = !m_isUsed && offset < 0xFFFFF0;
    if (result)
    {
        strncpy(m_name, name, sizeof(m_name));
        m_name[sizeof(m_name) - 1] = '\0';
        m_offset = offset / 16;
        m_size = 0;
        m_capacity = capacity / 16;
        m_directory = directory;
        m_isOpen = 1;
        m_isUsed = 1;
    }
    return result;
}

// Takes "directory/file" apart
static inline void SplitPath(const char* path, char* directory, char* name)
{
    u32 length = strlen(path);
    const char* slash = strchr(path, '/');
    u32 directoryLength = slash + 1 - path;
    u32 count = std::min<u32>(directoryLength, PackedDirectory::GetMaxName());
    strncpy(directory, path, count);
    directory[count] = '\0';
    u32 nameLength = path + length - slash + 1;
    count = std::min<u32>(nameLength, PackedFile::GetMaxName());
    strncpy(name, slash + 1, count);
    name[count] = '\0';
}

static inline bbool Exists()
{
    String8 name;
    name = GetHomeDirectory();
    name += s_fileName;
    NANDStatus status;
    return NANDGetStatus(name.CStr(), &status) == NAND_RESULT_OK;
}

PackStorage::PackStorage() : m_isOpen(false) {}

bbool PackStorage::Open()
{
    bbool result = m_isOpen;
    if (!result)
    {
        String8 name;
        name = GetHomeDirectory();
        name += s_fileName;
        bbool exists = Exists();
        for (u32 i = 0; i < 2 && !result; ++i)
        {
            bbool hasFile = exists || Create();
            bool isOpen = hasFile;
            isOpen = isOpen && m_file.Open(Path(name, 0), FileMode_Read | FileMode_Write, 0);
            bbool isValid = isOpen && m_file.GetSize() == GetStoredSize();
            result = isValid && ReadHeader();
            if (!result && m_file.IsOpen())
                m_file.Close();
            exists = result;
        }
        m_isOpen = result;
    }
    return result;
}

void PackStorage::Close()
{
    if (m_isOpen)
    {
        m_file.Close();
        m_isOpen = false;
    }
}

bbool PackStorage::CreateDirectory(const char* name)
{
    PackedDirectory* directory = NULL;
    bbool result = !FindDirectory(name, directory);
    result = result && FindFreeDirectory(directory);
    return result && directory->SetName(name);
}

bbool PackStorage::DeleteDirectory(const char* name)
{
    PackedDirectory* directory = NULL;
    bool result = FindDirectory(name, directory);
    if (result)
        result = directory->Reset();
    return result && WriteHeader();
}

bbool PackStorage::GetDirectory(const char* name, const PackedDirectory*& directory) const
{
    if (strlen(name) == 0)
    {
        directory = &m_root;
        return 1;
    }
    return FindDirectory(name, directory);
}

bbool PackStorage::NextDirectory(u32& index, const PackedDirectory*& directory) const
{
    while (index < c_directories && m_directories[index].m_name[0] == '\0')
        ++index;
    bbool result = index < c_directories;
    if (result)
        directory = &m_directories[index];
    return result;
}

bbool PackStorage::FindFile(const char* path, const PackedFile*& file) const
{
    char directoryName[32];
    char name[64];
    SplitPath(path, directoryName, name);
    const PackedDirectory* directory = NULL;
    return FindDirectory(directoryName, directory) && FindFile(name, directory, file);
}

bbool PackStorage::GetFile(u16 index, const PackedFile*& file) const
{
    bbool result = index < c_files;
    if (result)
        file = &m_files[index];
    return result;
}

bbool PackStorage::OpenFile(const char* path, u32 mode, PackedFile*& file)
{
    char directoryName[32];
    char name[64];
    SplitPath(path, directoryName, name);
    PackedDirectory* directory = NULL;
    bbool result = FindDirectory(directoryName, directory);
    if (result)
    {
        PackedFile* found = NULL;
        result = FindFile(name, directory, found);
        if (result && found)
            result = CanOpen(found, mode);
        else if (!found)
            result = CreateFile(name, directory, mode, found);
        if (result)
            file = found;
    }
    return result;
}

static inline bbool GetStart(const PackedFile* file, u32 position, u32& start)
{
    start = file->GetOffset() + position;
    return 1;
}

static inline bbool IsInside(const PackedFile* file, u32 start)
{
    return file->GetOffset() <= start && start < file->GetOffset() + file->GetSize();
}

static inline bbool HasRoom(const PackedFile* file, u32 start, u32 size)
{
    return file->GetOffset() <= start && start + size < file->GetOffset() + file->GetCapacity();
}

bbool PackStorage::ReadFile(void* data, u32 size, u32 position, const PackedFile* file, u32& done)
{
    bbool result = file && data;
    u32 start = 0;
    result = result && GetStart(file, position, start);
    result = result && IsInside(file, start);
    result = result && m_file.Seek(start, SeekOrigin_Begin) == start;
    result = result && m_file.Read(data, size, &done);
    if (result)
    {
        u32 end = start + done;
        if (end > file->GetOffset() + file->GetSize())
            done -= end - (file->GetOffset() + file->GetSize());
    }
    return result;
}

// Makes the file as long as what was written
static inline bbool Extend(PackedFile* file, u32 end)
{
    bbool result = 1;
    if (end > file->GetOffset() + file->GetSize())
    {
        u32 size = end - file->GetOffset();
        if (size < 1 << 18)
            file->m_size = size;
        else
            result = 0;
    }
    return result;
}

bbool PackStorage::WriteFile(const void* data, u32 size, u32 position, PackedFile* file, u32& done)
{
    bbool isValid = file && data;
    isValid = isValid && file->IsOpen();
    u32 start = 0;
    isValid = isValid && GetStart(file, position, start);
    isValid = isValid && HasRoom(file, start, size);
    isValid = isValid && m_file.GetSize() >= start + size;
    isValid = isValid && m_file.Seek(start, SeekOrigin_Begin) == start;
    isValid = isValid && m_file.Write(data, size, &done);
    bool result = isValid;
    if (result)
        result = Extend(file, start + done);
    return result;
}

bbool PackStorage::CloseFile(PackedFile* file)
{
    bbool result = file != NULL;
    if (result && file->IsOpen())
    {
        file->m_capacity = ((file->m_size + 31) & ~31) / 16;
        file->m_isOpen = 0;
        result = WriteHeader();
    }
    return result;
}

bbool PackStorage::DeleteFile(const char* path)
{
    char directoryName[32];
    char name[64];
    SplitPath(path, directoryName, name);
    PackedDirectory* directory = NULL;
    bbool result = FindDirectory(directoryName, directory);
    PackedFile* file = NULL;
    result = result && FindFile(name, directory, file);
    result = result && RemoveFile(directory, file);
    return result;
}

u32 PackStorage::GetStoredSize()
{
    return sizeof(PackHeader) + c_directories * c_directorySize;
}

bbool PackStorage::Create()
{
    String8 name;
    name = String8("/tmp");
    name += s_fileName;
    bbool result = 0;
    if (m_file.Open(Path(name, 0), FileMode_Create | FileMode_Write, 0))
    {
        new (static_cast<PackHeader*>(this)) PackHeader;
        bbool isWritten = m_file.Write(static_cast<PackHeader*>(this), sizeof(PackHeader));
        u32 left = c_directories * c_directorySize;
        void* data = AllocateAligned(c_writeSize, 32, MemoryId_CommandArgs, 0);
        memset(data, 0, c_writeSize);
        while (left && isWritten)
        {
            u32 count = std::min<u32>(c_writeSize, left);
            isWritten = isWritten && m_file.Write(data, count);
            left -= count;
        }
        FreeAligned(data);
        m_file.Close();
        result = isWritten && NANDMove(name.CStr(), GetHomeDirectory().CStr()) == NAND_RESULT_OK;
    }
    return result;
}

bbool PackStorage::ReadHeader()
{
    bbool result = m_file.Seek(0, SeekOrigin_Begin) == 0;
    u32 done = 0;
    result = result && m_file.Read(static_cast<PackHeader*>(this), sizeof(PackHeader), &done) && done == sizeof(PackHeader);
    result = result && IsValid();
    return result && CloseFiles();
}

bbool PackStorage::WriteHeader()
{
    bbool result = m_file.Seek(0, SeekOrigin_Begin) == 0;
    m_magic = c_changing;
    u32 done = 0;
    result = result && m_file.Write(static_cast<PackHeader*>(this), sizeof(PackHeader), &done) && done == sizeof(PackHeader);
    m_magic = c_magic;
    result = result && m_file.Seek(0, SeekOrigin_Begin) == 0;
    result = result && m_file.Write(static_cast<PackHeader*>(this), 8, &done) && done == 8;
    return result;
}

bbool PackStorage::CloseFiles()
{
    PackedFile* i = m_files;
    PackedFile* end = m_files + c_files;
    for (; i != end; ++i)
        i->m_isOpen = 0;
    return 1;
}

bbool PackedFile::IsFree()
{
    return !m_isUsed;
}

bbool PackStorage::FindFreeDirectory(PackedDirectory*& directory)
{
    directory = NULL;
    PackedDirectory* i = std::find_if(m_directories, m_directories + c_directories, std::mem_fun_ref(&PackedDirectory::IsFree));
    if (i != m_directories + c_directories)
        directory = i;
    return directory != NULL;
}

bbool PackedDirectory::IsFree()
{
    return m_name[0] == '\0';
}

bbool PackStorage::FindDirectory(const char* name, const PackedDirectory*& directory) const
{
    directory = NULL;
    const PackedDirectory* i = m_directories;
    const PackedDirectory* end = m_directories + c_directories;
    for (; i != end; ++i)
    {
        if (i->m_name[0] != '\0' && strcmp(name, i->m_name) == 0)
        {
            directory = i;
            break;
        }
    }
    return directory != NULL;
}

bbool PackStorage::FindDirectory(const char* name, PackedDirectory*& directory)
{
    const PackedDirectory* found;
    bbool result = static_cast<const PackStorage*>(this)->FindDirectory(name, found);
    directory = const_cast<PackedDirectory*>(found);
    return result;
}

bbool PackStorage::FindFile(const char* name, const PackedDirectory* directory, const PackedFile*& file) const
{
    file = NULL;
    const PackedFile* found;
    for (u32 i = 0; i < PackedDirectory::c_maxFiles; ++i)
    {
        u16 index = directory->GetFile(i);
        if (index < c_files)
        {
            found = &m_files[index];
            if (found->m_isUsed && strcmp(found->m_name, name) == 0)
            {
                file = found;
                break;
            }
        }
    }
    return file != NULL;
}

bbool PackStorage::FindFile(const char* name, PackedDirectory* directory, PackedFile*& file)
{
    const PackedFile* found;
    bbool result = static_cast<const PackStorage*>(this)->FindFile(name, directory, found);
    if (result)
        file = const_cast<PackedFile*>(found);
    return result;
}

bbool PackStorage::CanOpen(const PackedFile* file, u32 mode) const
{
    return mode == FileMode_Read && !file->IsOpen();
}

inline bbool PackStorage::FindFreeFile(PackedFile*& file)
{
    file = NULL;
    PackedFile* i = std::find_if(m_files, m_files + c_files, std::mem_fun_ref(&PackedFile::IsFree));
    if (i != m_files + c_files)
        file = i;
    return file != NULL;
}

bbool PackStorage::CreateFile(const char* name, PackedDirectory* directory, u32 mode, PackedFile*& file)
{
    file = NULL;
    bbool isNew = mode & FileMode_Create && mode & FileMode_Write;
    bool result = isNew;
    if (result)
        result = std::count(directory->m_files, directory->m_files + PackedDirectory::c_maxFiles, PackedDirectory::c_noFile) > 0;
    bbool canCreate = result;
    bool hasFile = canCreate;
    if (hasFile)
        hasFile = FindFreeFile(file);
    PackBlock block;
    bbool isCreated = hasFile && FindSpace(directory, block);
    if (isCreated)
    {
        isCreated = file->Create(name, block.first, block.second, GetIndex(directory));
        if (isCreated)
        {
            isCreated = directory->Add(GetIndex(file));
            if (!isCreated)
            {
                FillMemory(file, 0, sizeof(*file));
                file = NULL;
            }
        }
    }
    return isCreated;
}

u8 PackStorage::GetIndex(const PackedDirectory* directory) const
{
    return directory - m_directories;
}

u16 PackStorage::GetIndex(const PackedFile* file) const
{
    return file - m_files;
}

inline bbool PackStorage::GetArea(const PackedDirectory* directory, PackBlock& area) const
{
    bbool result = 0;
    if (directory)
    {
        area.first = GetIndex(directory) * c_directorySize + sizeof(PackHeader);
        area.second = c_directorySize;
        result = 1;
    }
    return result;
}

static inline bbool SortBlocks(PackBlockList<5>& used)
{
    bbool result = 1;
    if (used.size())
    {
        PackBlock* first = used.begin();
        std::sort(first, first + used.size());
        for (u32 i = 1; i < used.size() && result; ++i)
        {
            const PackBlock& a = used[i - 1];
            const PackBlock& b = used[i];
            result = 1;
            if (a.first + a.second > b.first && b.first + b.second > a.first)
                result = 0;
        }
    }
    return result;
}

// Sorted, and none may overlap another
inline bbool PackStorage::GetUsedBlocks(const PackedDirectory* directory, UsedBlocks& used) const
{
    bbool isValid = directory != NULL;
    for (u32 i = 0; i < PackedDirectory::c_maxFiles && isValid; ++i)
    {
        u16 index = directory->GetFile(i);
        if (index != 0xFFFF)
        {
            const PackedFile* file = NULL;
            isValid = GetFile(index, file);
            if (isValid)
                used.push_back(PackBlock(file->GetOffset(), file->GetCapacity()));
        }
    }
    bool result = isValid;
    if (result)
        result = SortBlocks(used);
    return result;
}

// Takes a used block out of the free ones
static inline bbool Subtract(PackBlockList<6>& free, const PackBlock& used)
{
    bbool result = 0;
    for (u32 i = 0; i < free.size(); ++i)
    {
        if (Contains(free[i], used))
        {
            PackBlock& block = free[i];
            u32 start = block.first;
            u32 size;
            PackBlock right;
            if (start == used.first)
            {
                start = used.first + used.second;
                size = block.second - used.second;
                right = PackBlock(0, 0);
            }
            else if (start + block.second == used.first + used.second)
            {
                size = block.second - used.second;
                right = PackBlock(0, 0);
            }
            else
            {
                // The size is wrong: it should be less what is used
                size = used.first - start;
                right = PackBlock(used.first + used.second, start + block.second - used.first + used.second);
            }
            block.first = start;
            block.second = size;
            if (right.second)
                free.insert(i + 1, right);
            result = 1;
            break;
        }
    }
    return result;
}

inline bbool PackStorage::GetFreeBlocks(const PackedDirectory* directory, UsedBlocks& used, FreeBlocks& free) const
{
    PackBlock area;
    bbool result = GetArea(directory, area);
    if (result)
    {
        free.push_back(area);
        for (u32 i = 0; i < used.size() && result; ++i)
            result = Subtract(free, used[i]);
    }
    return result;
}

static inline bbool GetLargest(const PackBlockList<6>& free, PackBlock& block)
{
    bbool result = 0;
    block = PackBlock(0, 0);
    for (u32 i = 0; i < free.size(); ++i)
    {
        if (free[i].second > block.second)
        {
            block = free[i];
            result = 1;
        }
    }
    return result;
}

bbool PackStorage::FindSpace(const PackedDirectory* directory, PackBlock& block) const
{
    UsedBlocks used;
    bbool isValid = GetUsedBlocks(directory, used);
    FreeBlocks free;
    bool result = isValid;
    if (result)
        result = GetFreeBlocks(directory, used, free);
    PackBlock largest;
    bbool hasFree = result;
    bool isFound = hasFree;
    if (isFound)
        isFound = GetLargest(free, largest);
    block = largest;
    return isFound;
}

bbool PackStorage::RemoveFile(PackedDirectory* directory, PackedFile* file)
{
    bbool isValid = directory && file;
    isValid = isValid && file->m_directory == GetIndex(directory);
    isValid = isValid && !file->IsOpen();
    bool result = isValid;
    if (result)
        result = directory->Remove(GetIndex(file));
    bbool isRemoved = 0;
    if (result)
    {
        FillMemory(file, 0, sizeof(*file));
        isRemoved = 1;
    }
    return isRemoved && WriteHeader();
}

}  // namespace engine
