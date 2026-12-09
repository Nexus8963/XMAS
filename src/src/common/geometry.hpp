#pragma once

#include "mesh.hpp"
#include <array>

namespace xmas {

enum class MeshId : uint32_t {
    CarouselBase = 0,     // Ornate golden carousel, canopy, poles, lights, presents, mini tree
    CarouselStar,         // Twinkling 3D golden Bethlehem star finial atop the carousel
    StarSparkle,          // 3D diamond/ray sparkle flare twinkling around the top star
    SantaSleigh,          // Santa Claus + ornate crimson & gold sleigh + toy sack
    Reindeer,             // Prancing reindeer with antlers, red/gold blanket, bell collar
    ReindeerRudolph,      // Lead reindeer with glowing red nose!
    Snowflake0,           // 3D Crystal Snowflake: Classic Stellar Dendrite
    Snowflake1,           // 3D Crystal Snowflake: Royal Fernlike Star
    Snowflake2,           // 3D Crystal Snowflake: Layered Hexagonal Ice Plate
    Snowflake3,           // 3D Crystal Snowflake: Crowned Forked Star
    VillageSquare,        // Snow-dusted cobblestone town square, lanterns, benches & snowy hills
    PineTree,             // Full snow-laden Nordic fir/pine tree
    WoodenHouseA,         // Cozy warm-timber Nordic chalet with snowy roof & glowing windows
    WoodenHouseB,         // Charming Falu-red wooden Nordic cottage with snowy roof & porch
    ChildBlue,            // Playful child in blue winter parka throwing snowballs
    ChildGreen,           // Playful child in green winter parka throwing snowballs
    ChildBerry,           // Playful child in berry-red winter parka throwing snowballs
    AdultCoatA,           // Strolling adult in warm camel winter coat
    AdultCoatB,           // Strolling adult in navy winter coat & crimson scarf
    AdultSeatedA,         // Adult sitting cozily on the wooden square bench
    AdultSeatedB,         // Companion adult sitting cozily on the wooden square bench
    Snowball,             // Crisp white snowball & splash puffs
    SmokePuff,            // Soft organic rising chimney smoke puff
    SteamPuff,            // Delicate bright-white rising hot cocoa steam puff
    CocoaStall,           // Cozy Christmas market booth serving hot cocoa & gingerbread
    EmilTree,             // Outdoor Christmas tree beside the left house decorated with baubles & lights
    EmilDecorating,       // Emil standing on a step-stool reaching up to hang an ornament on the tree
    Count
};

struct DemoMeshes {
    std::array<MeshData, static_cast<size_t>(MeshId::Count)> meshes;
};

// Shared heightfield (relative to plaza y = 0) so houses & fir trees sit flush on the snow
float getVillageGroundY(float x, float z);

DemoMeshes buildAllDemoMeshes();

} // namespace xmas
