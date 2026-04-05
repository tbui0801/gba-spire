#ifndef GS_SCENE_H
#define GS_SCENE_H

namespace gs
{

// Which scene to transition to next
enum class scene_type
{
    TITLE,
    ANCIENT_RELIC,  // pick a starter relic at game start (Neow's blessing)
    MAP,
    COMBAT,
    REWARD,
    REST,
    EVENT,          // random event with choices
    TREASURE,       // open a chest for loot
    SHOP,
    BOSS_REWARD,    // pick a rare relic after beating a boss
    GAME_OVER,
    VICTORY
};

// Abstract base class for all game scenes
class scene
{
public:
    virtual ~scene() = default;

    // Called every frame. Returns the next scene to switch to,
    // or the current scene type to keep running.
    virtual scene_type update() = 0;
};

} // namespace gs

#endif // GS_SCENE_H
