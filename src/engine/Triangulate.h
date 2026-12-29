#ifndef ENGINE_TRIANGULATE_H
#define ENGINE_TRIANGULATE_H

#include "Vec.h"

namespace engine {

// Cuts a polygon into triangles. Gives the number of triangles, or 0 if there
// are too many points or the polygon crosses itself
u32 Triangulate(const Vec2* points, u32 count, u16* indices);

}  // namespace engine

#endif  // ENGINE_TRIANGULATE_H
