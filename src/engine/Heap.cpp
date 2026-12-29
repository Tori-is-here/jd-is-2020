#include "Heap.h"
#pragma inline_max_size(60)

#include "Memory.h"

namespace engine {

// Without a branch, all bits if the numbers are equal
static inline s32 GetEqualMask(s32 a, s32 b) { return ~((a - b) | (b - a)) >> 31; }

// The bits of a word after the given one
static inline u32 GetMaskAfter(u32 bit)
{
    s32 equal = GetEqualMask(bit, 31);
    return ~equal & (0xFFFFFFFF >> (bit + 1));
}

static inline u32 RoundUp(u32 x) { return (x + 3) & ~3; }

// By the size of the blocks in a page
const u32 Heap::s_blockCounts[c_smallSizeCount] = {
    991, 503, 337, 253, 203, 169, 145, 127,
    113, 101, 92, 84, 78, 72, 67, 63,
    60, 56, 53, 51, 48, 46, 44, 42,
    40, 39, 37, 36, 35, 34, 32, 31,
};

const u32 Heap::s_wordCounts[c_smallSizeCount] = {
    31, 16, 11, 8, 7, 6, 5, 4,
    4, 4, 3, 3, 3, 3, 3, 2,
    2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 1, 1,
};

inline u32 Heap::GetUsedSize(u32 size)
{
    size += c_headerSize;
    return size < c_minBlockSize ? c_minBlockSize : size;
}

void* Heap::Allocate(u32 size)
{
    if (size == 0)
        return NULL;
    if (size >= c_maxSize)
        return NULL;

    u32 rounded = RoundUp(size);
    if (rounded <= c_maxSmallSize) {
        void* p = AllocateSmall(rounded);
        if (p)
            return p;
    }

    u32 blockSize = GetUsedSize(rounded);
    Block* block = TakeFree(blockSize);
    if (!block)
        return NULL;

    u32 total = block->GetFreeSize();
    u32 rest = total - blockSize;
    if (rest >= c_minBlockSize)
        AddFree(block->At(blockSize), rest, reinterpret_cast<void*>(-1), 0);
    else
        blockSize = total;
    return SetUsed(block, blockSize, size, 0, 0);
}

void Heap::Free(void* p)
{
    if (!p)
        return;
    if (p >= m_pages)
        FreeSmall(p);
    else
        FreeLarge(p);
}

void Heap::FreeLarge(void* p)
{
    Block* block = reinterpret_cast<Block*>(static_cast<u8*>(p) - c_headerSize);
    Check(block);

    Block* start = block;
    u32 size = block->GetSize();
    if (block->m_isPreviousFree) {
        start = reinterpret_cast<Block**>(block)[-1];
        RemoveFree(start);
        size += start->GetFreeSize();
    }

    Block* next = block->At(block->GetSize());
    void* unk;
    u32 unkSize;
    if (next->m_isFree) {
        unk = &next[1];
        unkSize = next->GetFreeSize() - 0x10;
        RemoveFree(next);
        size += next->GetFreeSize();
    } else {
        unk = NULL;
        unkSize = 0;
    }
    AddFree(start, size, unk, unkSize);
}

void* Heap::Resize(void* p, u32 size)
{
    u32 blockSize = GetUsedSize(RoundUp(size));
    Block* block = reinterpret_cast<Block*>(static_cast<u8*>(p) - c_headerSize);
    u32 oldSize = block->GetSize();
    if (oldSize >= blockSize) {
        if (oldSize < blockSize + c_minBlockSize)
            return p;

        Check(block);
        Block* rest = block->At(blockSize);
        Block* next = block->At(block->GetSize());
        u32 restSize = block->GetSize() - blockSize;
        void* unk;
        u32 unkSize;
        if (next->m_isFree) {
            unk = &next[1];
            unkSize = next->GetFreeSize() - 0x10;
            RemoveFree(next);
            restSize += next->GetFreeSize();
        } else {
            unk = NULL;
            unkSize = 0;
        }
        AddFree(rest, restSize, unk, unkSize);
        return SetUsed(block, blockSize, size, block->m_isPreviousFree, 0);
    }
    return NULL;
}

u32 Heap::GetSize(void* p) const
{
    u32 size;
    u32 headerSize;
    if (p < m_pages) {
        size = reinterpret_cast<Block*>(static_cast<u8*>(p) - c_headerSize)->GetSize();
        headerSize = c_headerSize;
    } else {
        size = GetPage(GetPageIndex(p))->GetBlockSize();
        headerSize = 0;
    }
    return size - headerSize;
}

void* Heap::Allocate(u32 size, u32 alignment)
{
    if (size == 0)
        return NULL;
    if (alignment <= 4)
        return Allocate(size);
    if (size >= c_maxSize)
        return NULL;

    u32 rounded = RoundUp(size);
    if (rounded <= c_maxSmallSize) {
        void* p = AllocateSmall(rounded, alignment);
        if (p)
            return p;
    }

    u32 blockSize = GetUsedSize(rounded);
    Block* first = TakeFree(blockSize + alignment + 0xC);
    if (!first)
        return NULL;

    u32 data = (reinterpret_cast<u32>(first) + alignment + 0x10) & ~(alignment - 1);
    Block* block = reinterpret_cast<Block*>(data - c_headerSize);
    u32 firstSize = reinterpret_cast<u8*>(block) - reinterpret_cast<u8*>(first);
    u32 total = first->GetFreeSize() - firstSize;
    u32 rest = total - blockSize;
    if (rest >= c_minBlockSize)
        AddFree(block->At(blockSize), rest, reinterpret_cast<void*>(-1), 0);
    else
        blockSize = total;
    void* p = SetUsed(block, blockSize, size, 1, 0);
    if (p)
        AddFree(first, firstSize, reinterpret_cast<void*>(-1), 0);
    return p;
}

void* Heap::Reallocate(void* p, u32 size, u32 alignment, u32 inPlace)
{
    if (alignment <= 4) {
        if (inPlace && p && p < m_pages && size) {
            void* result = Resize(p, size);
            if (result)
                return result;
        }
        void* result = Allocate(size);
        if (p && result) {
            u32 oldSize = GetSize(p);
            u32 newSize = GetSize(result);
            CopyMemory(result, p, Min(newSize, oldSize));
            Free(p);
        }
        return result;
    }

    if (inPlace && p && p < m_pages && size && (reinterpret_cast<u32>(p) & (alignment - 1)) == 0) {
        void* result = Resize(p, size);
        if (result)
            return result;
    }
    void* result = Allocate(size, alignment);
    if (p && result) {
        u32 oldSize = GetSize(p);
        u32 newSize = GetSize(result);
        CopyMemory(result, p, Min(newSize, oldSize));
        Free(p);
    }
    return result;
}

void Heap::Init(u32 size, void* start, bbool unk)
{
    m_start = static_cast<u8*>(start);
    m_pages = m_start + size;
    m_end = m_start + size;
    FillMemory(m_lists, 0, sizeof(m_lists));
    FillMemory(m_listBits, 0, sizeof(m_listBits));
    m_freePage = c_noPage;
    m_fullPage = c_noPage;
    for (u32 i = 0; i < c_smallSizeCount; ++i)
        m_sizePages[i] = c_noPage;
    InitLast();
    AddFree(reinterpret_cast<Block*>(m_start), size - c_headerSize, NULL, 0);
}

bbool Heap::AddFree(Block* block, u32 size, void* unk, u32 unkSize)
{
    u32 index = GetListIndex(size);
    Block* next = m_lists[index];
    u32 word = index >> 5;
    m_listBits[word] |= 1 << (31 - (index - (word << 5)));

    Block* end = reinterpret_cast<Block*>(size + reinterpret_cast<u32>(block));
    block->m_isFree = 1;
    block->m_freeSize = size / 4;
    block->m_nextInList = next;
    block->m_previousInList = NULL;
    if (next)
        next->m_previousInList = block;
    m_lists[index] = block;

    reinterpret_cast<Block**>(end)[-1] = block;
    end->m_isPreviousFree = 1;
    return 1;
}

void* Heap::SetUsed(Block* block, u32 blockSize, u32 size, bbool isPreviousFree, bbool isNextKept)
{
    block->m_isFree = 0;
    block->m_isPreviousFree = isPreviousFree != 0;
    block->m_size = blockSize / 4;
    block->m_unused = blockSize - size;
    if (!isNextKept) {
        Block* next = block->At(block->GetSize());
        if (!next->m_isFree)
            next->m_isPreviousFree = 0;
    }
    return block->GetData();
}

Heap::Block* Heap::FindInList(Block* list, u32 size)
{
    if (!list)
        return NULL;
    if (size == list->GetFreeSize())
        return list;

    // A block that fits exactly, or leaves enough for another one
    Block* first = list;
    Block* best = NULL;
    while (list) {
        u32 blockSize = list->GetFreeSize();
        if (size == blockSize || blockSize >= size + 0x90) {
            if (best && list < best && blockSize <= best->GetFreeSize() + 0x64)
                best = NULL;
            if (!best || blockSize < best->GetFreeSize()) {
                best = list;
                if (size == blockSize)
                    return best;
            }
        }
        list = list->m_nextInList;
    }
    if (best)
        return best;

    list = first;
    while (list) {
        u32 blockSize = list->GetFreeSize();
        if (blockSize >= size && (!best || blockSize < best->GetFreeSize())) {
            best = list;
            if (size == blockSize)
                return best;
        }
        list = list->m_nextInList;
    }
    return best;
}

Heap::Block* Heap::TakeFree(u32 size)
{
    Block* block = FindFree(size);
    if (!block)
        return NULL;

    // The last block is kept for the pages if there is another one
    if (block == GetLast()->GetPrevious()) {
        Block* other = FindFree(block->GetFreeSize() + 4);
        if (other)
            block = other;
    }
    if (block)
        RemoveFree(block);
    return block;
}

Heap::Block* Heap::FindFree(u32 size)
{
    u32 index = GetListIndex(size);
    Block* block = FindInList(m_lists[index], size);
    if (!block) {
        u32 word = index >> 5;
        u32 bit = index - (word << 5);
        u32 bits = m_listBits[word] & GetMaskAfter(bit);
        if (bits)
            bit = __cntlzw(bits);
        else {
            for (++word; word < c_listWordCount; ++word) {
                bits = m_listBits[word];
                if (bits) {
                    bit = __cntlzw(bits);
                    break;
                }
            }
            if (word >= c_listWordCount)
                return NULL;
        }
        index = bit + (word << 5);
        block = FindInList(m_lists[index], GetListSize(index));
    }
    return block;
}

void Heap::RemoveFree(Block* block)
{
    u32 index = GetListIndex(block->GetFreeSize());
    Block* first = m_lists[index];
    if (first == block && !block->m_nextInList) {
        u32 word = index >> 5;
        u32 mask = 1 << (31 - (index - (word << 5)));
        m_listBits[word] &= ~mask;
    }
    if (first == block) {
        m_lists[index] = block->m_nextInList;
        if (m_lists[index])
            m_lists[index]->m_previousInList = NULL;
    } else {
        block->m_previousInList->m_nextInList = block->m_nextInList;
        if (block->m_nextInList)
            block->m_nextInList->m_previousInList = block->m_previousInList;
    }
}

u8* Heap::MovePages(s32 distance)
{
    Block* last = GetLast();
    Block* block = last->GetPrevious();
    s32 size = distance + (block ? block->GetFreeSize() : 0);
    if (size < static_cast<s32>(c_minBlockSize))
        return NULL;
    if (block)
        RemoveFree(block);
    else
        block = last;
    m_pages += distance;
    if (!InitLast())
        return NULL;
    if (!AddFree(block, size, &block[1], block->GetFreeSize() - 0x10))
        return NULL;
    return m_pages;
}

u32 Heap::GetListIndex(u32 size)
{
    if (size < 0x200)
        return (size - c_minBlockSize) / 4;
    u32 power = 31 - __cntlzw(size);
    u32 start = 1 << power;
    return ((power - 9) << 6) + (size - start) / (start >> 6) + 0x7C;
}

u32 Heap::GetListSize(u32 index)
{
    if (index < 0x7C)
        return index * 4 + c_minBlockSize;
    index -= 0x7C;
    u32 power = index >> 6;
    u32 start = 1 << (power + 9);
    u32 rest = index - (power << 6);
    return start + rest * (start >> 6);
}

bbool Heap::InitLast()
{
    Block* last = GetLast();
    last->m_isFree = 0;
    last->m_isPreviousFree = 1;
    last->m_size = 1;
    last->m_unused = 4;
    return 1;
}

void* Heap::AllocateSmall(u32 size)
{
    s32 sizeIndex = GetSizeIndex(size);
    u32& list = m_sizePages[sizeIndex];
    u32 index = list;
    Page* page = GetPage(index);
    if (!page) {
        if (m_freePage == c_noPage) {
            if (m_pageCount < c_noPage - 1) {
                Page* added = reinterpret_cast<Page*>(MovePages(-static_cast<s32>(c_pageSize)));
                if (added) {
                    m_pages = reinterpret_cast<u8*>(added);
                    ++m_pageCount;
                    m_freePage = GetPageIndex(added);
                    added->Init(size);
                    added->m_next = c_noPage;
                    added->m_previous = c_noPage;
                }
            }
            if (m_freePage == c_noPage)
                return NULL;
        }
        MovePage(m_freePage, list, m_freePage);
        index = list;
        page = GetPage(index);
        page->Init(size);
    }

    u32 block = page->FindFree();
    u32 mask = 0x80000000 >> (block & 31);
    page->GetFreeBits()[block >> 5] &= ~mask;
    if (page->IsFull())
        MovePage(index, m_fullPage, list);
    return page->m_data + block * page->GetBlockSize();
}

void* Heap::AllocateSmall(u32 size, u32 alignment)
{
    size = alignment * ((size - 1) / alignment + 1);
    if (size <= c_maxSmallSize)
        return AllocateSmall(size);
    return NULL;
}

void Heap::FreeSmall(void* p)
{
    u32 index = GetPageIndex(p);
    Page* page = GetPage(index);
    u32 sizeIndex = page->m_sizeIndex;
    if (page->IsFull())
        MovePage(index, m_sizePages[sizeIndex], m_fullPage);

    u32 pageSizeIndex = page->m_sizeIndex;
    u32 block = (static_cast<u8*>(p) - page->m_data) / GetSmallSize(pageSizeIndex);
    page->GetFreeBits(pageSizeIndex)[block >> 5] |= 0x80000000 >> (block & 31);
    if (page->IsEmpty()) {
        MovePage(index, m_freePage, m_sizePages[sizeIndex]);
        u8* start = m_pages;
        while (start < m_end && reinterpret_cast<Page*>(start)->IsEmpty()) {
            u32 none = c_noPage;
            MovePage(m_pageCount - 1, none, m_freePage);
            --m_pageCount;
            start = MovePages(c_pageSize);
            m_pages = start;
        }
    }
}

void Heap::MovePage(u32 index, u32& to, u32& from)
{
    Page* page = GetPage(index);
    if (from == index) {
        from = page->m_next;
        if (page->m_next != c_noPage)
            GetPage(page->m_next)->m_previous = c_noPage;
    } else {
        GetPage(page->m_previous)->m_next = page->m_next;
        if (page->m_next != c_noPage)
            GetPage(page->m_next)->m_previous = page->m_previous;
    }

    if (to != c_noPage)
        GetPage(to)->m_previous = index;
    page->m_next = to;
    page->m_previous = c_noPage;
    to = index;
}

// The word of a page that has no blocks in use
inline u32 Heap::GetFullWord(u32 word, u32 sizeIndex)
{
    u32 last = s_wordCounts[sizeIndex] - 1;
    if (word < last || (s_blockCounts[sizeIndex] & 31) == 0)
        return 0xFFFFFFFF;
    s32 equal = GetEqualMask(word, last);
    return equal & ~(0xFFFFFFFF >> (s_blockCounts[sizeIndex] - (last << 5)));
}

void Heap::Page::Init(u32 size)
{
    u32 sizeIndex = (size - 4) / 4;
    m_sizeIndex = sizeIndex;
    u32 count = s_wordCounts[sizeIndex];
    u32* bits = GetFreeBits();
    FillMemory(bits, -1, (count - 1) * 4);
    bits[static_cast<s32>(count - 1)] = GetFullWord(count - 1, m_sizeIndex);
}

u32 Heap::Page::FindFree()
{
    u32* bits = GetFreeBits();
    u32 count = s_wordCounts[m_sizeIndex];
    for (u32 i = 0; i < count; ++i) {
        u32 word = bits[i];
        if (word)
            {
            u32 bit = __cntlzw(word);
            return (i << 5) + bit;
        }
    }
    return 0xFFFFFFFF;
}

bbool Heap::Page::IsEmpty()
{
    u32 count = s_wordCounts[m_sizeIndex];
    u32* bits = GetFreeBits();
    for (u32 i = 0; i < count - 1; ++i) {
        if (bits[i] != 0xFFFFFFFF)
            return 0;
    }
    return bits[static_cast<s32>(count - 1)] == GetFullWord(count - 1, m_sizeIndex);
}

bbool Heap::Page::IsFull()
{
    u32 count = s_wordCounts[m_sizeIndex];
    u32* bits = GetFreeBits();
    for (u32 i = 0; i < count; ++i) {
        if (bits[i])
            return 0;
    }
    return 1;
}

void Heap::Check(Block* block) {}

void Heap::Shutdown() {}

}  // namespace engine
