#ifndef ENGINE_HEAP_H
#define ENGINE_HEAP_H

#include "EngineTypes.h"

namespace engine {

// Divides a piece of the console's memory into blocks. Small blocks are in pages at the end of the memory, which have
// blocks of one size each.
class Heap {
public:
    Heap() {}
    ~Heap() {}

    void Init(u32 size, void* start, bbool unk);
    void Shutdown();

    void* Allocate(u32 size);
    void* Allocate(u32 size, u32 alignment);
    void* Reallocate(void* p, u32 size, u32 alignment, u32 inPlace);
    void Free(void* p);
    u32 GetSize(void* p) const;

    bbool Contains(const void* p) const { return p >= m_start && p < m_end; }

private:
    enum {
        c_headerSize = 4,
        c_minBlockSize = 0x10,
        c_maxSize = 0x8000000,
        c_maxSmallSize = 0x80,
        c_pageSize = 0x1000,
        c_noPage = 0x7FFFFFF,
        c_smallSizeCount = c_maxSmallSize / 4,
        c_listCount = 1276,
        c_listWordCount = 40
    };

    // Sizes are in words
    struct Block {
        u8* GetData() { return reinterpret_cast<u8*>(this) + c_headerSize; }
        u32 GetSize() const { return m_size * 4; }
        u32 GetFreeSize() const { return m_freeSize * 4; }
        Block* At(s32 offset) { return reinterpret_cast<Block*>(reinterpret_cast<u8*>(this) + offset); }
        // The free block before this one
        Block* GetPrevious() { return m_isPreviousFree ? reinterpret_cast<Block**>(this)[-1] : NULL; }

        union {
            struct {
                u32 m_isFree : 1;
                u32 m_isPreviousFree : 1;
                u32 m_unused : 5;  // bytes that weren't asked for
                u32 m_size : 25;
            };
            struct {
                u32 : 1;
                u32 m_freeSize : 31;
            };
        };
        // Only in free blocks, which also have their own address at their end
        Block* m_previousInList;
        Block* m_nextInList;
    };

    static u32 GetSmallSize(u32 sizeIndex) { return sizeIndex * 4 + 4; }
    static u32 GetSizeIndex(u32 size) { return (size - 4) / 4; }

    struct Page {
        u32 GetBlockSize() const { return GetSmallSize(m_sizeIndex); }
        u32* GetFreeBits(u32 sizeIndex) { return reinterpret_cast<u32*>(reinterpret_cast<u8*>(this) + (0xFF8 - s_wordCounts[sizeIndex] * 4)); }
        u32* GetFreeBits() { return GetFreeBits(m_sizeIndex); }

        void Init(u32 size);
        u32 FindFree();
        bbool IsEmpty();
        bbool IsFull();

        u8 m_data[c_pageSize - 8];
        u32 m_previous : 27;
        u32 : 5;
        u32 m_next : 27;
        u32 m_sizeIndex : 5;
    };

    static const u32 s_blockCounts[c_smallSizeCount];
    static const u32 s_wordCounts[c_smallSizeCount];

    static u32 GetUsedSize(u32 size);
    static u32 GetFullWord(u32 word, u32 sizeIndex);

    u32 GetPageIndex(const void* p) const { return static_cast<u32>(m_end - (static_cast<const u8*>(p) + 1)) / c_pageSize; }
    u8* GetPageStart(u32 index) const { return index == c_noPage ? NULL : m_end - (index + 1) * c_pageSize; }
    Page* GetPage(u32 index) const { return reinterpret_cast<Page*>(GetPageStart(index)); }
    Block* GetLast() const { return reinterpret_cast<Block*>(m_pages - c_headerSize); }

    void FreeLarge(void* p);
    void* Resize(void* p, u32 size);
    bbool AddFree(Block* block, u32 size, void* unk, u32 unkSize);
    void* SetUsed(Block* block, u32 blockSize, u32 size, bbool isPreviousFree, bbool isNextKept);
    Block* FindInList(Block* list, u32 size);
    Block* TakeFree(u32 size);
    Block* FindFree(u32 size);
    void RemoveFree(Block* block);
    u8* MovePages(s32 distance);
    u32 GetListIndex(u32 size);
    u32 GetListSize(u32 index);
    bbool InitLast();
    void Check(Block* block);

    void* AllocateSmall(u32 size);
    void* AllocateSmall(u32 size, u32 alignment);
    void FreeSmall(void* p);
    void MovePage(u32 index, u32& to, u32& from);

    u8* m_start;
    u8* m_pages;
    u8* m_end;
    Block* m_lists[c_listCount];
    u32 m_listBits[c_listWordCount];
    u32 m_pageCount;
    u32 m_freePage;
    u32 m_fullPage;
    u32 m_sizePages[c_smallSizeCount];
};

}  // namespace engine

#endif  // ENGINE_HEAP_H
