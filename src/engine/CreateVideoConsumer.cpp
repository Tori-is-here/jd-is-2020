#include "WiiVideoConsumer.h"

#include "Memory.h"

namespace engine {

VideoConsumer* CreateVideoConsumer(const VideoConsumerSettings& settings)
{
    return new (MemoryId_Video) WiiVideoConsumer(settings);
}

void DestroyVideoConsumer(VideoConsumer* x) { delete x; }

}  // namespace engine
