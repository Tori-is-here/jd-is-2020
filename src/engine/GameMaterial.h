#ifndef ENGINE_GAME_MATERIAL_H
#define ENGINE_GAME_MATERIAL_H

#include "Template.h"

namespace engine {

// What is known about a kind of ground
class GameMaterial : public SharedTemplate {
public:
    u8 m_unk30[0x34];
    u32 m_group;
};

class GameMaterialList {
public:
    // Each material has to be unloaded as often as it was loaded
    GameMaterial* Load(const Path& path);
    void Unload(GameMaterial* x);
    const GameMaterial* Find(const StringId& id);
};
extern GameMaterialList* g_gameMaterials;

}  // namespace engine

#endif  // ENGINE_GAME_MATERIAL_H
