#include "Memory.h"

extern "C" void* malloc(size_t size)
{
    engine::MemoryManager* manager = engine::MemoryManager::Get();
    return manager->Allocate(size, 0, manager->GetHeaps());
}

extern "C" void* calloc(size_t count, size_t size)
{
    void* p = malloc(count * size);
    memset(p, 0, count * size);
    return p;
}

namespace engine {

static bbool s_ready;

MemoryManager* MemoryManager::s_instance;

// The heaps to try when one is full
const u32 MemoryManager::c_otherHeaps[Heap_Count][4] = {
    {Heap_Mem2, Heap_Mem2Large, Heap_Mem1Small, c_none},
    {c_none, c_none, c_none, c_none},
    {Heap_Mem1, Heap_Mem2Large, Heap_Mem1Small, c_none},
    {c_none, c_none, c_none, c_none},
    {Heap_Mem2, Heap_Mem1, Heap_Mem1Small, c_none},
};

u32 MemoryManager::GetHeap(size_t size, s32 id)
{
    if (id == 86)
        return Heaps_Mem2Small;
    if ((Get()->IsUnk998() && id != 94 && id != 2) || id == 36)
        return Heaps_Mem2Large;

    u32 heaps = Get()->GetHeaps();
    if (heaps)
        return heaps;

    switch (id) {
    case 1:
    case 3:
    case 4:
    case 6:
    case 7:
    case 8:
    case 11:
    case 13:
    case 14:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 25:
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
    case 33:
    case 34:
    case 35:
    case 45:
    case 46:
    case 47:
    case 48:
    case 49:
    case 50:
    case 51:
    case 52:
    case 54:
    case 55:
    case 60:
    case 61:
    case 76:
    case 78:
        return Heaps_Mem2;
    case 5:
    case 10:
    case 27:
    case 37:
    case 40:
        return Heaps_Mem1;
    case 77:
        return size < 0x19000 ? Heaps_Mem1 : Heaps_Mem1Small;
    case 79:
        return Heaps_Mem2;
    case 36:
        return Heaps_Mem2Large;
    case 9:
    case 12:
    case 15:
    case 24:
    case 26:
    case 38:
    case 44:
        return Heaps_Mem2;
    case 2:
    case 94:
        return Heaps_Mem2Small;
    default:
        return Heaps_Mem2;
    }
}

MemoryManager MemoryManager::s_object;

void MemoryManager::Create()
{
    s_instance = &s_object;
    s_instance->Init();
}

void MemoryManager::Destroy()
{
    s_object.Shutdown();
    s_instance = NULL;
}

void MemoryManager::Init()
{
    if (s_ready)
        return;
    s_ready = 1;

    u8* start;
    u32 size = static_cast<u8*>(OSGetMEM1ArenaHi()) - static_cast<u8*>(OSGetMEM1ArenaLo());
    start = static_cast<u8*>(OSAllocFromMEM1ArenaLo(size, 0x20));
    m_heaps[Heap_Mem1].Init(size - 0x600000, start, 1);
    m_heaps[Heap_Mem1Small].Init(0x600000, start + (size - 0x600000), 1);

    u32 size2 = static_cast<u8*>(OSGetMEM2ArenaHi()) - static_cast<u8*>(OSGetMEM2ArenaLo());
    u8* start2 = static_cast<u8*>(OSAllocFromMEM2ArenaLo(size2, 0x20));
    m_heaps[Heap_Mem2].Init(size2 - 0x1500000, start2, 1);
    m_heaps[Heap_Mem2Small].Init(0x300000, start2 + (size2 - 0x1500000), 1);
    m_heaps[Heap_Mem2Large].Init(0x1200000, start2 + (size2 - 0x1200000), 1);

    m_mutex.Init();
    FillMemory(m_stacks, 0, sizeof(m_stacks));
    m_unk99C = 0;
    m_unk9A0 = 0;
    OnThreadStart();
}

void MemoryManager::Shutdown()
{
    m_heaps[Heap_Mem1].Shutdown();
    m_heaps[Heap_Mem1Small].Shutdown();
    m_heaps[Heap_Mem2].Shutdown();
    m_heaps[Heap_Mem2Small].Shutdown();
    m_heaps[Heap_Mem2Large].Shutdown();
    m_mutex.Shutdown();
    s_ready = 0;
}

// Sets the type and the scale that the processor's quantizer 6 loads and stores
static inline void SetQuantizer6(register u32 x)
{
    asm { mtspr GQR6, x }
}

void MemoryManager::OnThreadStart()
{
    for (u32 i = 1; i < ThreadInfo::c_count; ++i) {
        if (!m_stacks[i].m_used) {
            m_stacks[i].m_used = 1;
            m_thread.Set(i);
            break;
        }
    }
    m_unk998.Set(0);

    // How the processor converts floats to and from smaller numbers
    OSInitFastCast();
    SetQuantizer6(0x0F070F07);
}

void MemoryManager::OnThreadEnd() { m_stacks[m_thread.Get()].m_used = 0; }

void MemoryManager::SetUnk998(bbool x) { m_unk998.Set(x != 0); }

bbool MemoryManager::IsUnk998() const { return m_unk998.Get() == 1; }

void* MemoryManager::Allocate(size_t size, u32 alignment, u32 heaps)
{
    if (size == 0)
        return NULL;

    m_mutex.Lock();
    void* p = NULL;
    if (heaps & (Heaps_Extra0 | Heaps_Extra1)) {
        Heap* extra = m_extraHeaps[(heaps & Heaps_Extra0) == 0];
        if (extra)
            p = extra->Allocate(size, alignment);
    }
    if (!p) {
        u32 other = Heap_Mem2;
        if (size <= 0x80)
            other = Heap_Mem1;
        u32 heap = GetFirstHeap(heaps, other);
        p = m_heaps[heap].Allocate(size, alignment);
        if (!p && !(heaps & Heaps_NoOther)) {
            u32 used = c_none;
            p = AllocateOther(size, alignment, heap, used);
        }
    }
    m_mutex.Unlock();
    return p;
}

void* MemoryManager::AllocateOther(size_t size, u32 alignment, u32 heap, u32& used)
{
    void* p = NULL;
    used = c_none;
    u32 i = 0;
    u32 next = c_otherHeaps[heap][0];
    while (next != c_none && !p) {
        used = next;
        p = m_heaps[used].Allocate(size, alignment);
        next = c_otherHeaps[heap][++i];
    }
    return p;
}

void MemoryManager::Free(void* p)
{
    m_mutex.Lock();
    if (p) {
        u32 extra = FindExtraHeap(p);
        if (extra != c_none)
            m_extraHeaps[extra]->Free(p);
        else
            m_heaps[FindHeap(p)].Free(p);
    }
    m_mutex.Unlock();
}

void* MemoryManager::Reallocate(void* p, size_t size, u32 alignment)
{
    if (!p)
        return Allocate(size, alignment, GetHeaps());
    if (size == 0) {
        Free(p);
        return NULL;
    }

    m_mutex.Lock();
    u32 index = FindHeap(p);
    u32 heaps = GetHeaps();
    Heap* heap = &m_heaps[index];
    void* result = heap->Reallocate(p, size, alignment, heaps & Heaps_Unk8);
    if (!result) {
        u32 used;
        result = AllocateOther(size, alignment, index, used);
        if (result)
            Copy(p, result, heap, &m_heaps[used]);
        heap->Free(p);
    }
    m_mutex.Unlock();
    return result;
}

void MemoryManager::Copy(void* from, void* to, Heap* fromHeap, Heap* toHeap)
{
    u32 fromSize = fromHeap->GetSize(from);
    u32 toSize = toHeap->GetSize(to);
    CopyMemory(to, from, Min(toSize, fromSize));
}

u32 MemoryManager::FindHeap(const void* p) const
{
    for (u32 i = 0; i < Heap_Count; ++i) {
        if (m_heaps[i].Contains(p))
            return i;
    }
    return c_none;
}

}  // namespace engine
