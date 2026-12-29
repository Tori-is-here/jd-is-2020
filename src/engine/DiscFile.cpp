#include "WiiFile.h"
#include "Engine.h"
#include "Thread.h"

#include <revolution/os.h>

namespace engine {

// A thread that waits for the disc
struct PendingRead {
    static const s32 c_stopped = -2;

    volatile s32 m_result;  // 0 while it waits
    OSThread* m_thread;
};

bbool g_discIsSlow;
static volatile s32 s_readCount;
static bbool s_hasAlarm;
static Vector<PendingRead*>* s_pending;
static bbool s_canRead;
static OSAlarm s_alarm;
static Mutex s_mutex;

void InitDiscReads()
{
    s_mutex.Init();
    s_pending = new (Allocate(sizeof(Vector<PendingRead*>), MemoryId_Thread)) Vector<PendingRead*>;
    s_canRead = 1;
}

// Lets the threads that wait for the disc end
void StopDiscReads()
{
    ScopedLock lock(s_mutex);
    s_canRead = 0;
    for (Vector<PendingRead*>::Iterator i = s_pending->begin(); i != s_pending->end(); ++i)
    {
        PendingRead* pending = *i;
        pending->m_result = PendingRead::c_stopped;
        if (pending->m_thread)
            OSResumeThread(pending->m_thread);
    }
}

DiscFile::DiscFile() : m_entry(c_noEntry), m_buffer(NULL), m_retries(0)
{
    FillMemory(&m_info, 0, sizeof(m_info));
}

DiscFile::~DiscFile()
{
    if (m_entry != c_noEntry)
        Close();
}

bbool DiscFile::Open(const Path& path, u32 mode, u32 unk)
{
    Close();

    String8 name = GetFiles()->MakeName(path);
    m_entry = DVDConvertPathToEntrynum(name.CStr());
    m_entry = CallFileCallback(m_entry, 3);
    if (m_entry == c_noEntry)
    {
        if (m_retries == 0)
            return Open(path, mode, ++m_retries);
    }
    else
        m_retries = 0;

    if (m_entry != c_noEntry)
    {
        if (DVDFastOpen(m_entry, &m_info))
            m_buffer = new (MemoryId_ReadBuffer) ReadBuffer(c_bufferSize, GetSize(), this);
        else
        {
            m_entry = c_noEntry;
            Close();
        }
    }
    return m_entry != c_noEntry;
}

void DiscFile::Close()
{
    if (m_entry != c_noEntry)
    {
        DVDClose(&m_info);
        m_entry = c_noEntry;
    }
    delete m_buffer;
    m_buffer = NULL;
    FillMemory(&m_info, 0, sizeof(m_info));
}

u64 DiscFile::GetSize()
{
    return m_info.length;
}

bbool DiscFile::Read(void* data, u32 size, u32* done)
{
    *done = 0;
    if (m_entry != c_noEntry)
    {
        u8* to = static_cast<u8*>(data);
        s32 left = size;
        *done += ReadBuffered(left, to);
        if (left > 0)
        {
            u32 count = (left + 0x201F) & ~0x1F;
            count = count < c_bufferSize ? count : c_bufferSize;
            u32 fileSize = GetSize();
            u32 last;
            if (fileSize > count)
                last = (fileSize - count + 3) & ~3;
            else
            {
                last = 0;
                count = (fileSize + 0x1F) & ~0x1F;
            }
            while (left > 0 && m_buffer->GetPosition() < fileSize)
            {
                m_buffer->Fill(Min(m_buffer->GetPosition() & ~3, last), count);
                *done += ReadBuffered(left, to);
            }
        }
    }
    return *done;
}

u64 DiscFile::Seek(u64 offset, u16 origin)
{
    if (m_entry == c_noEntry)
        return 0;
    return m_buffer->Seek(offset, origin);
}

void* DiscFile::GetHandle()
{
    if (m_entry == c_noEntry)
        return reinterpret_cast<void*>(-1);
    return &m_info;
}

static inline void AtomicIncrement(volatile s32* x)
{
    register volatile s32* p = x;
    register s32 value;
    asm
    {
    retry:
        lwarx value, 0, p
        addi value, value, 1
        stwcx. value, 0, p
        bne- retry
    }
}

static inline void AtomicDecrement(volatile s32* x)
{
    register volatile s32* p = x;
    register s32 value;
    asm
    {
    retry:
        lwarx value, 0, p
        subi value, value, 1
        stwcx. value, 0, p
        bne- retry
    }
}

static void OnAlarm(OSAlarm* alarm, OSContext* context)
{
    g_discIsSlow = 1;
}

static inline void StartAlarm()
{
    BOOL enabled = OSDisableInterrupts();
    AtomicIncrement(&s_readCount);
    if (s_readCount == 1)
        OSSetAlarm(&s_alarm, OS_MSEC_TO_TICKS(1000), OnAlarm);
    OSRestoreInterrupts(enabled);
}

static void OnRead(s32 result, DVDFileInfo* info)
{
    BOOL enabled = OSDisableInterrupts();
    OSCancelAlarm(&s_alarm);
    AtomicDecrement(&s_readCount);
    if (s_readCount)
        OSSetAlarm(&s_alarm, OS_MSEC_TO_TICKS(1000), OnAlarm);
    OSRestoreInterrupts(enabled);

    PendingRead* pending = static_cast<PendingRead*>(info->cb.userData);
    if (pending->m_result == 0)
    {
        pending->m_result = result ? result : -1;
        if (pending->m_thread)
            OSResumeThread(pending->m_thread);
    }
}

static inline bbool AddPendingRead(PendingRead* pending)
{
    ScopedLock lock(s_mutex);
    bbool canRead = s_canRead;
    if (canRead)
        s_pending->push_back(pending);
    else
        pending->m_result = PendingRead::c_stopped;
    return canRead;
}

static inline void RemovePendingRead(PendingRead* pending)
{
    ScopedLock lock(s_mutex);
    Vector<PendingRead*>::Iterator i = Find(s_pending->begin(), s_pending->end(), pending);
    if (IsDifferent(i, s_pending->end()))
        s_pending->erase(i);
}

s32 DiscFile::ReadDisc(void* data, u32 size, u32 offset)
{
    if (!s_hasAlarm)
    {
        s_hasAlarm = 1;
        OSCreateAlarm(&s_alarm);
    }
    StartAlarm();

    PendingRead pending;
    pending.m_result = 0;
    pending.m_thread = OSGetCurrentThread();
    m_info.cb.userData = &pending;
    bbool canRead = AddPendingRead(&pending);
    if (canRead)
    {
        DVDReadAsyncPrio(&m_info, data, size, offset, OnRead, 2);
        BOOL enabled = OSDisableInterrupts();
        while (pending.m_result == 0)
            OSSuspendThread(pending.m_thread);
        OSRestoreInterrupts(enabled);
    }

    if (canRead && pending.m_result != PendingRead::c_stopped)
        RemovePendingRead(&pending);
    else
    {
        if (canRead)
            DVDCancel(&m_info.cb);
        OSExitThread(reinterpret_cast<void*>(-1));
    }

    s32 status = CallFileCallback(DVDGetCommandBlockStatus(&m_info.cb), 1);
    if (status)
    {
        if (m_retries == 0)
        {
            ++m_retries;
            DVDCancel(&m_info.cb);
            return ReadDisc(data, size, offset);
        }
    }
    else
        m_retries = 0;
    if (status == 0)
        return pending.m_result > 0 ? pending.m_result : 0;
    return status;
}

u32 DiscFile::ReadAt(void* data, u32 offset, u32 size)
{
    s32 result = ReadDisc(data, size, offset);
    return result < 0 ? 0 : result;
}

u32 DiscFile::ReadBuffered(s32& size, u8*& to)
{
    u32 count = m_buffer->Read(to, size);
    size -= count;
    to += count;
    return count;
}

}  // namespace engine
