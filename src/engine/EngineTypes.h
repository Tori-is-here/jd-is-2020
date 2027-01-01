#ifndef ENGINE_ENGINE_TYPES_H
#define ENGINE_ENGINE_TYPES_H

#include <revolution/types.h>

// The engine is compiled so that no other function is inlined
#define ALWAYS_INLINE __attribute__((always_inline))
#define NEVER_INLINE __attribute__((never_inline))

namespace engine {

void* CopyMemory(void* to, const void* from, size_t size);
void FillMemory(void* to, int value, size_t size);
int Format(char* to, size_t size, const char* format, ...);

template <class T>
inline T Min(const T& a, const T& b) ALWAYS_INLINE;
template <class T>
inline T Min(const T& a, const T& b) { return b < a ? b : a; }
template <class T>
inline T Max(const T& a, const T& b) ALWAYS_INLINE;
template <class T>
inline T Max(const T& a, const T& b) { return a > b ? a : b; }
// The smaller one itself
template <class T>
inline const T& GetSmaller(const T& a, const T& b) ALWAYS_INLINE;
template <class T>
inline const T& GetSmaller(const T& a, const T& b) { return b < a ? b : a; }
// The larger one itself
template <class T>
inline const T& GetLarger(const T& a, const T& b) { return a < b ? b : a; }

// The engine's own boolean, as large as a register
typedef s32 bbool;

// What the memory is for, given to operator new
enum MemoryId {
    MemoryId_Std = 1,
    MemoryId_Scene = 6,
    MemoryId_Animation = 7,
    MemoryId_CommandArgs = 9,
    MemoryId_Default = 10,
    MemoryId_Physics = 14,
    MemoryId_Graphic = 15,
    MemoryId_Shader = 17,
    MemoryId_Game = 18,
    MemoryId_Unk14 = 20,
    MemoryId_World = 23,
    MemoryId_Mesh = 24,
    MemoryId_Thread = 26,
    MemoryId_Frise = 29,
    MemoryId_AfterFx = 31,
    MemoryId_VertexBuffer = 37,
    MemoryId_Template = 49,
    MemoryId_Actor = 54,
    MemoryId_Serializer = 55,
    MemoryId_ReadBuffer = 57,
    MemoryId_File = 58,
    MemoryId_Stream = 59,
    MemoryId_VideoSound = 60,
    MemoryId_Sound = 61,
    MemoryId_Archive = 62,
    MemoryId_GameLog = 63,
    MemoryId_Video = 76,
    MemoryId_VideoCodec = 77,
    MemoryId_VideoParser = 78,
    MemoryId_VideoBuffer = 79,
    MemoryId_Brick = 80,
    MemoryId_FileResource = 85,
    MemoryId_Sequence = 87,
    MemoryId_VideoOther = 89,
    MemoryId_SpawnInfo = 92,
    MemoryId_Material = 97,
    MemoryId_HashMap = 101
};

void* Allocate(size_t size);
void* Allocate(size_t size, u32 id);
void Free(void* p);
void* AllocateAligned(size_t size, u32 alignment);
void* AllocateAligned(size_t size, u32 alignment, u32 id, u32 unk);
void* ReallocateAligned(void* p, size_t size, u32 alignment);
void FreeAligned(void* p);

}  // namespace engine

// The same as in <new>
#ifndef STD_PLACEMENT_NEW_
#define STD_PLACEMENT_NEW_
inline void* operator new(size_t, void* p) ALWAYS_INLINE;
inline void* operator new(size_t, void* p) { return p; }
#endif
void* operator new(size_t size, engine::MemoryId id);
void* operator new[](size_t size, engine::MemoryId id);
void* operator new(size_t size, engine::MemoryId id, u32 alignment);

#endif  // ENGINE_ENGINE_TYPES_H
