#include "player_registry.h"
#include "../../core/feature_registry.h"
#include "../../core/game_adapter.h"
#include "../../spawners/peds_catalog.h"
#include "../../spawners/animals_catalog.h"
#include "../../../../vicemenu/sdk/inc/natives.h"

namespace supermenu {

void registerPlayerMods() {
    auto& r = registry();

    r.add(makeToggle("player.god", "God Mode", "Prevent player damage.",
        Category::Player, [](bool value) {
            return game().setPlayerInvulnerable(value);
        }));
    r.add(makeToggle("player.stamina", "Infinite Stamina",
        "Maintain player stamina.", Category::Player,
        [](bool value) {
            return game().setPlayerStaminaInfinite(value);
        }));
    r.add(makeToggle("player.no_ragdoll", "No Ragdoll",
        "Prevent ragdoll reactions.", Category::Player,
        [](bool value) {
            return game().setPlayerNoRagdoll(value);
        }));
    r.add(makeToggle("player.invisible", "Invisibility",
        "Hide the player model.", Category::Player,
        [](bool value) {
            return game().setPlayerVisible(!value);
        }));
    r.add(makeToggle("player.transparency", "Semi Transparency",
        "Set player opacity to 50 percent.", Category::Player,
        [](bool value) {
            return game().setPlayerAlpha(value ? 128 : 255);
        }));
    r.add(makeToggle("player.freeze", "Freeze Player",
        "Freeze player movement.", Category::Player,
        [](bool value) {
            return game().setPlayerFrozen(value);
        }));
    r.add(makeAction("player.heal", "Heal Player",
        "Restore health and vitals.", Category::Player,
        [] { return game().healPlayer(); }));
    r.add(makeAction("player.clean", "Clean Player",
        "Clear verified blood, damage, and wetness effects.",
        Category::Player,
        [] { return game().cleanPlayer(); }));
    r.add(makeToggle("player.gravity", "Player Gravity",
        "Enable or disable player gravity.", Category::Player,
        [](bool value) { return game().setGravity(value); }));
    r.add(makeSlider("player.move_speed", "Player Move Speed",
        "Set the player's movement rate.",
        Category::Player, 1.f, 5.f,
        [](float value) { return game().setPlayerMoveSpeed(value); }));
    r.add(makeSlider("player.weapon_damage", "Player Weapon Damage",
        "Multiply damage dealt by player weapons.",
        Category::Player, 0.25f, 10.f,
        [](float value) {
            return game().setPlayerWeaponDamage(value);
        }));
    r.add(makeSlider("player.accuracy", "Player Accuracy",
        "Set player aiming accuracy.",
        Category::Player, 0.f, 100.f,
        [](float value) {
            return game().setPlayerAccuracy(
                static_cast<int>(value)
            );
        }));
    r.add(makeAction("player.restore_original", "Restore Original Character",
        "Restore control to the preserved Jason or Lucia ped.",
        Category::Player,
        [] { return game().restoreOriginalPlayer(); }));
    r.add(makeAction("player.animal.jump", "Animal Jump",
        "Jump while controlling a verified animal ped.",
        Category::Player,
        [] { return game().animalJump(); }));
    r.add(makeAction("player.animal.bark", "Animal Bark or Call",
        "Play the animal bark/call task.",
        Category::Player,
        [] { return game().animalBark(); }));
    r.add(makeAction("player.animal.warn", "Animal Warn",
        "Play the verified animal warning task.",
        Category::Player,
        [] { return game().animalWarn(); }));
    r.add(makeAction("player.animal.fly", "Animal Flight",
        "Fly forward and upward while controlling a bird.",
        Category::Player,
        [] { return game().animalFly(); }));

    r.add(makeSubmenu(
        "player.spawner",
        "Player Model Spawner",
        "Browse and transform into verified player and character models.",
        Category::Player,
        "player.spawner."
    ));
    r.add(makeSubmenu(
        "player.animals",
        "Animal Spawner",
        "Browse and transform into verified animal models.",
        Category::Player,
        "player.animals."
    ));

    for (const PedCatalogEntry& entry : pedCatalog) {
        r.add(makeGroupedAction(
            std::string("player.spawner.model.") +
                std::to_string(entry.key),
            entry.name,
            std::string(entry.category) + " - verified " +
                entry.kind + " model",
            entry.category,
            Category::Player,
            [key = entry.key] {
                return game().transformPlayerByKey(key);
            }
        ));
    }

    for (const AnimalCatalogEntry& entry : animalCatalog) {
        r.add(makeGroupedAction(
            std::string("player.animals.model.") +
                std::to_string(entry.key),
            std::string("Animal: ") + entry.name,
            std::string(entry.category) +
                " - verified animal transformation",
            entry.category,
            Category::Player,
            [key = entry.key] {
                return game().transformPlayerByKey(key);
            }
        ));
    }
    r.add(makeToggle("player.never_wanted", "Never Wanted",
        "Prevent wanted-level increases.", Category::Player,
        [](bool value) {
            return game().setNeverWanted(value);
        }));
    r.add(makeAction("player.clear_wanted", "Clear Wanted",
        "Clear the current wanted level.", Category::Player,
        [] { return game().clearWanted(); }));
    r.add(makeToggle("player.police_ignore", "Police Ignore Player",
        "Make police ignore the player.", Category::Player,
        [](bool value) { return game().setPoliceIgnore(value); }));
    for (int level = 1; level <= 5; ++level) {
        r.add(makeAction(
            "player.wanted." + std::to_string(level),
            "Set Wanted Level " + std::to_string(level),
            "Raise the player's wanted level to " +
                std::to_string(level) + ".",
            Category::Player,
            [level] { return game().setWantedLevel(level); }
        ));
    }
    r.add(makeToggle("player.infinite_ammo", "Infinite Ammo",
        "Maintain the current weapon clip.", Category::Player,
        [](bool value) {
            return game().setInfiniteAmmo(value);
        }));
    r.add(makeAction("player.extra.stop_motion", "Stop Motion",
        "Stop the player's current velocity.", Category::Player,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            ENTITY::SET_ENTITY_VELOCITY(ped, Vector3{0.f, 0.f, 0.f, 0.f});
            return true;
        }));
    r.add(makeAction("player.extra.max_health", "Set Max Health",
        "Set player maximum health to 1000.", Category::Player,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            ENTITY::SET_ENTITY_MAX_HEALTH(ped, 1000);
            ENTITY::SET_ENTITY_HEALTH(ped, 1000, Entity{}, FALSE, FALSE);
            return true;
        }));
    r.add(makeToggle("player.extra.collision", "Player Collision",
        "Enable or disable collision on the player.", Category::Player,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            ENTITY::SET_ENTITY_COLLISION(ped, value, TRUE, TRUE);
            return true;
        }));
    r.add(makeAction("player.extra.jump", "Trigger Jump",
        "Force the player jump task.", Category::Player,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            TASK::TASK_JUMP(ped, TRUE);
            return true;
        }));
    r.add(makeAction("player.extra.launch_up", "Launch Up",
        "Launch the player vertically.", Category::Player,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            ENTITY::SET_ENTITY_VELOCITY(ped, Vector3{0.f, 0.f, 30.f, 0.f});
            return true;
        }));
    r.add(makeAction("player.extra.launch_forward", "Launch Forward",
        "Launch the player in the facing direction.", Category::Player,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            Vector3 forward = ENTITY::GET_ENTITY_FORWARD_VECTOR(ped);
            ENTITY::SET_ENTITY_VELOCITY(ped,
                Vector3{forward.x * 35.f, forward.y * 35.f, 12.f, 0.f});
            return true;
        }));
    r.add(makeAction("player.extra.passive_combat", "Passive Combat",
        "Set the player combat movement to passive.", Category::Player,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            PED::SET_PED_COMBAT_MOVEMENT(ped, 0);
            return true;
        }));
    r.add(makeAction("player.extra.defensive_combat", "Defensive Combat",
        "Set the player combat movement to defensive.", Category::Player,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            PED::SET_PED_COMBAT_MOVEMENT(ped, 1);
            return true;
        }));
    r.add(makeAction("player.extra.aggressive_combat", "Aggressive Combat",
        "Set the player combat movement to aggressive.", Category::Player,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            PED::SET_PED_COMBAT_MOVEMENT(ped, 2);
            return true;
        }));
    r.add(makeSlider("player.extra.melee_damage", "Melee Damage",
        "Adjust melee damage dealt by the AI system.",
        Category::Player, 0.25f, 10.f,
        [](float value) {
            PED::SET_AI_MELEE_WEAPON_DAMAGE_MODIFIER(value);
            return true;
        }));
    r.add(makeAction("player.extra.reset_melee_damage", "Reset Melee Damage",
        "Restore default melee damage.", Category::Player,
        [] {
            PED::RESET_AI_MELEE_WEAPON_DAMAGE_MODIFIER();
            return true;
        }));
    r.add(makeSlider("player.extra.swim_speed", "Swim Speed",
        "Adjust player swim movement speed.",
        Category::Player, 1.f, 5.f,
        [](float value) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            PED::SET_PED_MAX_MOVE_BLEND_RATIO(ped, value);
            return true;
        }));
    r.add(makeAction("player.extra.clean_damage", "Clean Player Damage",
        "Clear blood, dirt, and wetness.", Category::Player,
        [] { return game().cleanPlayer(); }));
    r.add(makeAction("player.extra.reset_alpha", "Reset Appearance Alpha",
        "Restore full player opacity.", Category::Player,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            ENTITY::RESET_ENTITY_ALPHA(ped);
            return true;
        }));
    r.add(makeAction("player.extra.request_collision", "Load Collision",
        "Request collision around the player.", Category::Player,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            Vector3 position = ENTITY::GET_ENTITY_COORDS(ped, TRUE);
            STREAMING::REQUEST_COLLISION_AT_COORD(position);
            return true;
        }));
    r.add(makeToggle("player.extra.freeze_collision", "Freeze On Collision",
        "Freeze or unfreeze waiting for collisions.", Category::Player,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            ENTITY::SET_ENTITY_SHOULD_FREEZE_WAITING_ON_COLLISION(ped, value);
            return true;
        }));
    r.add(makeAction("player.extra.armor_full", "Restore Full Armor",
        "Restore all available player armor/vitals.", Category::Player,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            for (int i = 0; i < 6; ++i) {
                const float max = PED::VI_GET_PED_VITAL_MAX(ped, i);
                if (max > 0.f) PED::VI_SET_PED_VITAL(ped, max, i);
            }
            return true;
        }));
    r.add(makeAction("player.extra.reset_heading", "Reset Heading",
        "Face the player north.", Category::Player,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            ENTITY::SET_ENTITY_HEADING(ped, 0.f);
            return true;
        }));
    r.add(makeAction("player.extra.stop_rotation", "Stop Rotation",
        "Clear all player angular velocity.", Category::Player,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            ENTITY::SET_ENTITY_ANGULAR_VELOCITY(
                ped, Vector3{0.f, 0.f, 0.f, 0.f});
            return true;
        }));
    r.add(makeAction("player.extra.spin", "Spin Player",
        "Apply a short rotational movement.", Category::Player,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            ENTITY::SET_ENTITY_ANGULAR_VELOCITY(
                ped, Vector3{0.f, 0.f, 6.f, 0.f});
            return true;
        }));

    const char* unavailable[] = {
        "Infinite Health", "Infinite Oxygen", "No Fall Damage",
        "No Critical Damage", "Auto Health Regen", "Auto Armor Regen",
        "Infinite Armor", "Super Run", "Super Sprint", "Super Jump",
        "Double Jump", "Air Control", "Fast Swimming",
        "Underwater Walking", "No Sliding", "Custom Walk Speed",
        "Custom Swim Speed", "Freeze Animation", "Random Outfit",
        "Save Outfit", "Load Outfit", "Random Ped Variation",
        "Change Player Model", "Change Player Voice",
        "Reset Appearance", "No Reload", "Instant Reload",
        "Fast Weapon Switching", "Aim Stability", "Custom Recoil",
        "Custom Weapon Damage", "Custom Melee Damage",
        "Fast Melee", "Infinite Special Ability",
        "Custom Wanted Level", "Disable Dispatch",
        "Disable Police Helicopters", "Disable Police Search",
        "Hide Player Blip", "Fake Player Blip",
        "Super Punch", "Super Kick", "Low Gravity", "High Gravity",
        "Moon Jump", "Spin Player", "Player Slow Motion",
        "Clean Player", "Set Heading", "Disable Controls"
    };

    for (const char* name : unavailable)
        r.add(makeToggle(
            std::string("player.unavailable.") + name,
            name, "Feature is listed but not verified in this SDK.",
            Category::Player
        ));
}

} // namespace supermenu
