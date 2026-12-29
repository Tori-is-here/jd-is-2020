#include "WiiFile.h"
#include "Engine.h"

#include <revolution/nand.h>

namespace engine {

void InitDiscReads();

static const char* const s_savePrefix = "ps/";
static const char* const s_downloadPrefix = "ps/dwldmaps/";

// Whether the file is in the console's memory
static inline bbool IsSavePath(const Path& path)
{
    String8 text;
    path.ToString(text);
    return strncmp(text.CStr(), s_downloadPrefix, strlen(s_downloadPrefix)) == 0;
}

// Takes the prefix from the path
static inline bbool ToSavePath(const Path& path, Path& to)
{
    String8 text;
    path.ToString(text);
    bbool result = strncmp(text.CStr(), s_downloadPrefix, strlen(s_downloadPrefix)) == 0;
    if (result)
        to = Path(text.CStr() + strlen(s_downloadPrefix), 0);
    return result;
}

bbool MakeDirectory(const Path& path)
{
    if (FileExists(path))
        return 1;
    return CreateDirectory(path);
}

bbool RemoveDirectory(const Path& path)
{
    return DeleteDirectory(path);
}

void Unk1258A4()
{
    InitDiscReads();
}

File::File() : m_file(NULL) {}

File::~File()
{
    delete m_file;
    m_file = NULL;
}

bbool File::Open(const Path& path, u32 mode, u32 unk)
{
    Close();

    String8 text;
    path.ToString(text);
    bool isRfp = strncmp(text.CStr(), "rfp:", 4) == 0;
    Path rest;
    if (isRfp)
    {
        rest = Path(text.CStr() + 4, 0);
        rest.SetWritable();
    }
    const Path& p = isRfp ? rest : path;

    bbool result;
    String8 unused;
    if (IsSavePath(p))
    {
        m_file = new (MemoryId_File) PackFile;
        Path save;
        result = ToSavePath(p, save) && m_file->Open(save, mode, unk);
    }
    else
    {
        if (isRfp)
            m_file = new (MemoryId_File) RfpFile;
        else
            m_file = new (MemoryId_File) DiscFile;
        result = m_file->Open(p, mode, unk);
    }
    return result;
}

void File::Close()
{
    if (m_file)
        m_file->Close();
}

u64 File::GetSize()
{
    if (m_file)
        return m_file->GetSize();
    return 0;
}

bbool File::Read(void* data, u32 size, u32* done)
{
    if (m_file)
        return m_file->Read(data, size, done);
    return 0;
}

bbool File::Read(void* data, u32 size)
{
    u32 done;
    return Read(data, size, &done);
}

bbool File::Write(const void* data, u32 size, u32* done)
{
    if (m_file)
        return m_file->Write(data, size, done);
    return 0;
}

bbool File::Write(const void* data, u32 size)
{
    u32 done;
    return Write(data, size, &done);
}

u64 File::Seek(u64 offset, u16 origin)
{
    if (m_file)
        return m_file->Seek(offset, origin);
    return 0;
}

void* File::GetHandle()
{
    if (m_file)
        return m_file->GetHandle();
    return reinterpret_cast<void*>(-1);
}

bbool FileExists(const Path& path)
{
    if (IsSavePath(path))
    {
        Path save;
        bbool result = ToSavePath(path, save) && PackFileExists(save);
        return result;
    }
    return CallFileCallback(DVDConvertPathToEntrynum(GetFiles()->MakeName(path).CStr()) != -1, 2);
}

bbool DeleteFile(const Path& path)
{
    bbool result = 0;
    if (IsSavePath(path))
    {
        Path save;
        result = ToSavePath(path, save) && PackDelete(save);
    }
    return result;
}

const String8& GetHomeDirectory()
{
    static String8 s_home("");
    if (s_home.IsEmpty())
    {
        char home[64];
        if (NANDGetHomeDir(home) == NAND_RESULT_OK)
            s_home = home;
    }
    return s_home;
}

bbool HasRoom(u32 blocks, u32 files, u32* answer)
{
    if (NANDCheck(blocks, files, answer) == NAND_RESULT_OK && *answer == 0)
        return 1;
    return 0;
}

bbool ListFiles(const Path& path, Vector<FileEntry>& files, bbool unk)
{
    Vector<FileEntry>::Iterator i;
    Vector<FileEntry>::Iterator end;
    bbool result = 0;
    if (IsSavePath(path))
    {
        Path save;
        result = ToSavePath(path, save) && PackListFiles(save, files, unk);
        if (result)
        {
            for (i = files.begin(), end = files.end(); i != end; ++i)
            {
                String8 text(s_downloadPrefix);
                text += i->m_path.ToString();
                i->m_path.Set(text, i->m_path.GetFlags(), 1);
            }
        }
    }
    return result;
}

bbool CreateDirectory(const Path& path)
{
    bbool result = 0;
    if (IsSavePath(path))
    {
        Path save;
        result = ToSavePath(path, save);
        if (!save.IsDefault())
            result = result && PackCreateDirectory(save);
    }
    return result;
}

bbool DeleteDirectory(const Path& path)
{
    bbool result = 0;
    if (IsSavePath(path))
    {
        Path save;
        result = ToSavePath(path, save);
        if (!save.IsDefault())
            result = result && PackDeleteDirectory(save);
    }
    return result;
}

const char* GetSavePrefix()
{
    return s_savePrefix;
}

}  // namespace engine
