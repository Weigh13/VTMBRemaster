// What this fork takes back to the original's (sim/original_rules.hpp), and
// the faults found in play on the Switch (docs/SWITCH_ORIGINAL_RULES.md).
#include "character_rules.hpp"
#include "test_support.hpp"

#include "openbl/game/furniture_cover.hpp"
#include "openbl/game/melee_aim.hpp"
#include "openbl/game/options.hpp"
#include "openbl/game/session.hpp"
#include "openbl/game/wall_cover.hpp"
#include "openbl/sim/damage.hpp"
#include "openbl/sim/loose_things.hpp"
#include "openbl/sim/npc.hpp"
#include "openbl/sim/original_rules.hpp"
#include "openbl/sim/world.hpp"
#include "openbl/vfs/game_filesystem.hpp"

#include <doctest/doctest.h>

#include <cmath>

using namespace openbl;

namespace {

struct Original {
    Original() { sim::original_rules = true; }
    ~Original() { sim::original_rules = false; }
};

formats::BspFile map_of(const char* text) {
    formats::BspFile bsp;
    bsp.entity_pairs = formats::parse_bsp_entity_pairs(text);
    return bsp;
}

} // namespace

TEST_CASE("Original rules: OpenBL's own in a fight are off") {
    const Original original;
    const sim::Rules rules = test::character_rules();
    const auto him = sim::Character::from_template(rules, "Player_Malkavian", 1);
    sim::MeleeWeapon gun;
    gun.range = {600, 1200};
    CHECK(gun.range.share(5000) == 1.0f);
    CHECK_FALSE(sim::headshots(gun));
    CHECK(sim::headshot_scale(him) == 1.0f);
    CHECK_FALSE(game::kMeleeAim);
    CHECK_FALSE(game::kWallCover);
    CHECK_FALSE(game::kFurnitureCover);
    CHECK_FALSE(sim::kLooseThings);
    const game::Settings s;
    CHECK_FALSE(s.alternative_balancing);
    CHECK_FALSE(s.shoulder_view);
    CHECK_FALSE(s.wall_cover);
}

TEST_CASE("Arriving in a map: the landmark's OnEnterMapHere comes before the map's OnMapLoad") {
    const auto bsp = map_of(R"(
{ "classname" "worldspawn" }
{ "classname" "info_landmark" "targetname" "mark" "origin" "0 0 0" "OnEnterMapHere" ",,,0,-1,here()," }
{ "classname" "logic_auto" "OnMapLoad" ",,,0,-1,loaded()," }
)");
    const sim::Rules rules = test::character_rules();
    sim::RecordingScriptHost scripts;
    sim::World to(bsp, &scripts);
    to.set_rules(&rules);
    sim::LevelChange change;
    change.landmark = "mark";
    for (const bool again : {false, true}) {
        scripts.calls.clear();
        to.hold_map_loads();
        again ? to.revisit() : to.start(false);
        to.advance(0);
        CHECK(scripts.calls.empty());
        to.arrive(change, sim::Character::from_template(rules, "Player_Malkavian", 1));
        to.advance(0);
        REQUIRE(scripts.calls.size() == 2);
        CHECK(scripts.calls[0].statement == "here()");
        CHECK(scripts.calls[1].statement == "loaded()");
    }
}

TEST_CASE("A weapon dropped beside a wall lies on this side of it") {
    const auto dir = test::game_dir();
    if (!dir) {
        return;
    }
    const vfs::GameFileSystem fs(*dir);
    const sim::Rules rules = sim::Rules::load(fs);
    const auto bsp = formats::parse_bsp(*fs.read("maps/sm_warehouse_1.bsp"));
    sim::World world(bsp);
    world.set_rules(&rules);
    world.set_player_character(sim::Character::from_template(rules, "Player_Brujah", 1));
    world.set_files(&fs);
    world.load_prop_collision(fs);
    world.start();
    world.spawn_player();
    int tried = 0;
    for (sim::EntityId id = 0; id < world.entity_count() && tried < 8; ++id) {
        sim::Entity* e = world.entity(id);
        if (!e || e->hidden() || !world.character(id) || !sim::npc_character_class(e->classname())) {
            continue;
        }
        // Up against the nearest wall that way, which is then on its right.
        const formats::Vec3 at = e->position();
        for (int k = 0; k < 8; ++k) {
            const float yaw = 45.0f * static_cast<float>(k), r = yaw * 0.017453292f;
            const formats::Vec3 mid{at[0], at[1], at[2] + 20.0f};
            const sim::Trace t = world.trace(mid, {mid[0] + 400 * std::cos(r), mid[1] + 400 * std::sin(r), mid[2]}, {-4, -4, -4},
                                             {4, 4, 4}, sim::contents::Solid, id);
            if (t.fraction >= 1.0f || t.start_solid || t.entity >= 0) {
                continue;
            }
            e->place(world, {t.end[0], t.end[1], at[2]}, yaw + 90.0f);
            const sim::EntityId laid = world.drop_weapon(id);
            if (laid == sim::kNoEntity) {
                break;
            }
            ++tried;
            const formats::Vec3 o = world.entity(laid)->origin();
            const sim::Trace back = world.trace({o[0], o[1], o[2] + 2.0f}, {t.end[0], t.end[1], mid[2]}, {0, 0, 0}, {0, 0, 0},
                                                sim::contents::Solid, id);
            CHECK_FALSE(back.start_solid);
            break;
        }
    }
    CHECK(tried > 0);
}
