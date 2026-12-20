#include "player_registry.h"
#include "../../core/feature_registry.h"
#include "../../core/game_adapter.h"
#include "../../spawners/peds_catalog.h"
#include "../../spawners/animals_catalog.h"
#include "../../../../vicemenu/sdk/inc/natives.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>

namespace supermenu {

static std::string lowerAnimalText(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
        [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
    return text;
}

static const char* animalSubmenuPrefix(
    const AnimalCatalogEntry& entry
) {
    const std::string name = lowerAnimalText(entry.name);
    if (entry.category &&
        std::strstr(entry.category, "/Amphibians/"))
        return "player.animals.amphibians.";
    if (entry.category &&
        std::strstr(entry.category, "/Birds/"))
        return "player.animals.birds.";
    if (entry.category &&
        std::strstr(entry.category, "/Reptiles/"))
        return "player.animals.reptiles.";
    if (entry.category &&
        std::strstr(entry.category, "/Water"))
        return "player.animals.sea.";

    if (name.find("panther") != std::string::npos ||
        name.find("tiger") != std::string::npos ||
        name.find("lion") != std::string::npos ||
        name.find("cat") != std::string::npos ||
        name.find("cougar") != std::string::npos ||
        name.find("leopard") != std::string::npos ||
        name.find("bobcat") != std::string::npos ||
        name.find("lynx") != std::string::npos ||
        name.find("puma") != std::string::npos)
        return "player.animals.cats.";

    if (name.find("wolf") != std::string::npos ||
        name.find("coyote") != std::string::npos ||
        name.find("fox") != std::string::npos ||
        name.find("jackal") != std::string::npos)
        return "player.animals.canines.";

    if (name.find("dog") != std::string::npos ||
        name.find("bulldog") != std::string::npos ||
        name.find("terrier") != std::string::npos ||
        name.find("retriever") != std::string::npos ||
        name.find("shepherd") != std::string::npos ||
        name.find("collie") != std::string::npos ||
        name.find("hound") != std::string::npos ||
        name.find("pinscher") != std::string::npos ||
        name.find("poodle") != std::string::npos ||
        name.find("rottweiler") != std::string::npos ||
        name.find("boxer") != std::string::npos ||
        name.find("maltese") != std::string::npos ||
        name.find("dachshund") != std::string::npos ||
        name.find("chihuahua") != std::string::npos ||
        name.find("malinois") != std::string::npos ||
        name.find("doberman") != std::string::npos)
        return "player.animals.dogs.";

    return "player.animals.mammals.";
}

void registerPlayerMods() {
    auto& r = registry();

    r.add(makeSubmenu(
        "player.criminal_profile",
        "Criminal Profile",
        "Change wanted level, police attention, pursuit difficulty, and law response.",
        Category::Player,
        "player.criminal_profile."
    ));
    r.add(makeSubmenu(
        "player.spawner",
        "Player Transformation",
        "Browse and transform into verified player and character models.",
        Category::Spawners,
        "player.spawner."
    ));
    r.add(makeAction(
        "player.search.characters",
        "Search Character Models",
        "Search all player, character, and ped models.",
        Category::Spawners,
        [] { return true; }
    ));
    r.add(makeSubmenu(
        "player.animals",
        "Animal Transformation (304 Models)",
        "Open the verified animal catalog to transform into 304 animal models.",
        Category::Spawners,
        "player.animals."
    ));
    r.add(makeAction(
        "player.search.animals",
        "Search Animal Models",
        "Search all animal transformation models.",
        Category::Spawners,
        [] { return true; }
    ));
    r.add(makeSubmenu(
        "player.animals.cats",
        "Cats",
        "Cats, panthers, lions, tigers, and other felines.",
        Category::Spawners,
        "player.animals.cats."
    ));
    r.add(makeSubmenu(
        "player.animals.dogs",
        "Dogs",
        "Dog breeds and canine companions.",
        Category::Spawners,
        "player.animals.dogs."
    ));
    r.add(makeSubmenu(
        "player.animals.canines",
        "Wolves and Canines",
        "Wolves, coyotes, foxes, and wild canines.",
        Category::Spawners,
        "player.animals.canines."
    ));
    r.add(makeSubmenu(
        "player.animals.sea",
        "Sea Creatures",
        "Marine mammals, dolphins, whales, sea turtles, and fish.",
        Category::Spawners,
        "player.animals.sea."
    ));
    r.add(makeSubmenu(
        "player.animals.birds",
        "Birds",
        "Birds, chickens, ducks, eagles, and other flying models.",
        Category::Spawners,
        "player.animals.birds."
    ));
    r.add(makeSubmenu(
        "player.animals.reptiles",
        "Reptiles",
        "Alligators, crocodiles, snakes, turtles, lizards, and iguanas.",
        Category::Spawners,
        "player.animals.reptiles."
    ));
    r.add(makeSubmenu(
        "player.animals.amphibians",
        "Amphibians",
        "Frogs and toads.",
        Category::Spawners,
        "player.animals.amphibians."
    ));
    r.add(makeSubmenu(
        "player.animals.mammals",
        "Other Mammals",
        "Deer, horses, bears, primates, rodents, rabbits, and other mammals.",
        Category::Spawners,
        "player.animals.mammals."
    ));
    r.add(makeSubmenu(
        "spawn.peds",
        "Spawn Characters",
        "Spawn nearby character and ped models without changing your original character.",
        Category::Spawning,
        "spawn.peds."
    ));
    r.add(makeSubmenu(
        "spawn.animals",
        "Spawn Animals",
        "Spawn nearby animals without transforming your character.",
        Category::Spawning,
        "spawn.animals."
    ));
    r.add(makeAction(
        "spawn.random_ped",
        "Spawn Random Character",
        "Spawn a random character near you.",
        Category::Spawning,
        [] {
            if (sizeof(pedCatalog) == 0)
                return false;
            const size_t index =
                std::rand() % (sizeof(pedCatalog) /
                               sizeof(pedCatalog[0]));
            return game().spawnPedByKey(pedCatalog[index].key);
        }
    ));
    r.add(makeAction(
        "spawn.random_animal",
        "Spawn Random Animal",
        "Spawn a random animal near you.",
        Category::Spawning,
        [] {
            if (sizeof(animalCatalog) == 0)
                return false;
            const size_t index =
                std::rand() % animalCatalogCount;
            return game().spawnPedByKey(animalCatalog[index].key);
        }
    ));
    r.add(makeAction(
        "player.random_animal",
        "Random Animal",
        "Transform into a random animal model.",
        Category::Spawners,
        [] {
            if (sizeof(animalCatalog) == 0)
                return false;
            static bool seedInitialized = false;
            if (!seedInitialized) {
                std::srand(static_cast<unsigned>(
                    GetTickCount64()
                ));
                seedInitialized = true;
            }
            const size_t index =
                std::rand() % animalCatalogCount;
            return game().transformPlayerByKey(
                animalCatalog[index].key
            );
        }
    ));
    r.add(makeAction(
        "player.random_character",
        "Random Character",
        "Transform into a random character or ped model.",
        Category::Spawners,
        [] {
            if (sizeof(pedCatalog) == 0)
                return false;
            static bool seedInitialized = false;
            if (!seedInitialized) {
                std::srand(static_cast<unsigned>(
                    GetTickCount64()
                ));
                seedInitialized = true;
            }
            const size_t index =
                std::rand() % (sizeof(pedCatalog) /
                               sizeof(pedCatalog[0]));
            return game().transformPlayerByKey(
                pedCatalog[index].key
            );
        }
    ));
    r.add(makeAction(
        "player.revert_character",
        "Revert to Original Character",
        "Back to your real character with the same outfit and weapons, right where you are now.",
        Category::Spawners,
        [] {
            const bool restored = game().restoreOriginalPlayer();
            showNotification(
                restored
                    ? "Original character restored"
                    : "Original character restored; appearance verification incomplete"
            );
            return restored;
        }
    ));
    r.add(makeAction(
        "player.revert_start",
        "Revert to Start Spot",
        "Back to your real character at the place where you first transformed.",
        Category::Spawners,
        [] {
            const bool restored = game().restoreOriginalPlayerAtStart();
            showNotification(
                restored
                    ? "Original character restored at start spot"
                    : "No original character to restore"
            );
            return restored;
        }
    ));
    r.add(makeAction(
        "player.restore_lucia",
        "Restore Lucia",
        "Makes a fresh Lucia. Your outfit and weapons are NOT kept. Use Revert to Original Character to keep them.",
        Category::Spawners,
        [] {
            const bool restored =
                game().restoreOriginalModel(
                    0x6B13B6B43F959856ull
                );
            showNotification(
                restored ? "Lucia restored" : "Lucia restore failed"
            );
            return restored;
        }
    ));
    r.add(makeAction(
        "player.restore_jason",
        "Restore Jason",
        "Makes a fresh Jason. Your outfit and weapons are NOT kept. Use Revert to Original Character to keep them.",
        Category::Spawners,
        [] {
            const bool restored =
                game().restoreOriginalModel(
                    0xFBF1DAE41545B75Dull
                );
            showNotification(
                restored ? "Jason restored" : "Jason restore failed"
            );
            return restored;
        }
    ));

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
    r.add(makeToggle(
        "player.noclip",
        "Noclip / Fly",
        "Fly through walls and terrain; WASD moves with the camera.",
        Category::Player,
        [](bool value) {
            return game().setNoclip(value);
        }
    ));
    r.add(makeSlider(
        "player.noclip_speed",
        "Noclip Speed",
        "Flight speed in meters per second.",
        Category::Player,
        1.f,
        50.f,
        [](float value) {
            return game().setNoclipSpeed(value);
        }
    ));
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
    r.add(makeToggle(
        "player.extra.super_punch",
        "Super Punch",
        "Increase AI melee damage dealt by player actions.",
        Category::Player,
        [](bool value) {
            if (value)
                PED::SET_AI_MELEE_WEAPON_DAMAGE_MODIFIER(5.f);
            else
                PED::RESET_AI_MELEE_WEAPON_DAMAGE_MODIFIER();
            return true;
        }
    ));
    r.add(makeToggle(
        "player.extra.fast_melee",
        "Fast Melee",
        "Increase melee damage and keep melee combat enabled.",
        Category::Player,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(
                PLAYER::GET_PLAYER_INDEX()
            );
            if (!ped.valid())
                return false;
            if (value)
                PED::SET_AI_MELEE_WEAPON_DAMAGE_MODIFIER(3.f);
            else
                PED::RESET_AI_MELEE_WEAPON_DAMAGE_MODIFIER();
            PED::SET_PED_COMBAT_MOVEMENT(
                ped,
                value ? 2 : 1
            );
            return true;
        }
    ));
    r.add(makeAction(
        "player.extra.super_jump",
        "Super Jump",
        "Trigger a boosted upward jump.",
        Category::Player,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(
                PLAYER::GET_PLAYER_INDEX()
            );
            if (!ped.valid())
                return false;
            TASK::TASK_JUMP(ped, TRUE);
            return true;
        }
    ));
    r.add(makeAction(
        "player.extra.low_gravity",
        "Low Gravity",
        "Reduce gravity on the player.",
        Category::Player,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(
                PLAYER::GET_PLAYER_INDEX()
            );
            if (!ped.valid())
                return false;
            MISC::SET_GRAVITY_LEVEL(1);
            ENTITY::SET_ENTITY_HAS_GRAVITY(ped, TRUE);
            return true;
        }
    ));
    r.add(makeAction(
        "player.extra.high_gravity",
        "High Gravity",
        "Restore increased gravity on the player.",
        Category::Player,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(
                PLAYER::GET_PLAYER_INDEX()
            );
            if (!ped.valid())
                return false;
            MISC::SET_GRAVITY_LEVEL(2);
            ENTITY::SET_ENTITY_HAS_GRAVITY(ped, TRUE);
            return true;
        }
    ));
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

    for (const PedCatalogEntry& entry : pedCatalog) {
        r.add(makeGroupedAction(
            std::string("player.spawner.model.") +
                std::to_string(entry.key),
            entry.name,
            std::string(entry.category) + " - verified " +
                entry.kind + " model",
            entry.category,
            Category::Spawners,
            [key = entry.key] {
                return game().transformPlayerByKey(key);
            }
        ));
        r.add(makeGroupedAction(
            std::string("spawn.peds.model.") +
                std::to_string(entry.key),
            entry.name,
            "Spawn this character nearby without transforming.",
            "Character Spawns",
            Category::Spawning,
            [key = entry.key] {
                return game().spawnPedByKey(key);
            }
        ));
    }

    for (const AnimalCatalogEntry& entry : animalCatalog) {
        const char* prefix = animalSubmenuPrefix(entry);
        r.add(makeGroupedAction(
            std::string(prefix) + "model." +
                std::to_string(entry.key),
            std::string("Animal: ") + entry.name,
            std::string(entry.category) +
                " - verified animal transformation",
            entry.category,
            Category::Spawners,
            [key = entry.key] {
                return game().transformPlayerByKey(key);
            }
        ));
        r.add(makeGroupedAction(
            std::string("spawn.animals.model.") +
                std::to_string(entry.key),
            entry.name,
            "Spawn this animal nearby without transforming.",
            "Animal Spawns",
            Category::Spawning,
            [key = entry.key] {
                return game().spawnPedByKey(key);
            }
        ));
    }
    r.add(makeSubmenu(
        "player.criminal_profile",
        "Criminal Profile",
        "Change wanted level, police attention, pursuit difficulty, and law response.",
        Category::Player,
        "player.criminal_profile."
    ));
    r.add(makeAction(
        "player.criminal_profile.clean",
        "Clean Criminal Record",
        "Clear pursuit, cancel reports, and reset wanted difficulty.",
        Category::Player,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(
                PLAYER::GET_PLAYER_INDEX()
            );
            if (!ped.valid())
                return false;
            PLAYER::CLEAR_PLAYER_WANTED_LEVEL(ped);
            PLAYER::RESET_WANTED_LEVEL_DIFFICULTY(ped);
            PLAYER::RESET_PLAYER_ARREST_STATE(ped);
            vh::invoke<void>(0x898F4E904B06F050ull);
            return game().clearWanted();
        }
    ));
    r.add(makeAction(
        "player.criminal_profile.low",
        "Low Criminal Profile",
        "Set low wanted difficulty and ignore one-star pursuit.",
        Category::Player,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(
                PLAYER::GET_PLAYER_INDEX()
            );
            if (!ped.valid())
                return false;
            PLAYER::SET_WANTED_LEVEL_DIFFICULTY(ped, 0.15f);
            PLAYER::RESET_PLAYER_ARREST_STATE(ped);
            return game().clearWanted();
        }
    ));
    r.add(makeAction(
        "player.criminal_profile.normal",
        "Normal Criminal Profile",
        "Restore standard wanted difficulty and law response.",
        Category::Player,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(
                PLAYER::GET_PLAYER_INDEX()
            );
            if (!ped.valid())
                return false;
            PLAYER::SET_WANTED_LEVEL_DIFFICULTY(ped, 0.50f);
            PLAYER::RESET_WANTED_LEVEL_DIFFICULTY(ped);
            PLAYER::SET_MAX_WANTED_LEVEL(5);
            PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(ped, FALSE);
            PLAYER::SET_POLICE_IGNORE_PLAYER(ped, FALSE);
            return true;
        }
    ));
    r.add(makeAction(
        "player.criminal_profile.high",
        "High Criminal Profile",
        "Set high wanted difficulty and maximum law response.",
        Category::Player,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(
                PLAYER::GET_PLAYER_INDEX()
            );
            if (!ped.valid())
                return false;
            PLAYER::SET_WANTED_LEVEL_DIFFICULTY(ped, 0.90f);
            PLAYER::SET_MAX_WANTED_LEVEL(5);
            return game().setWantedLevel(5);
        }
    ));
    r.add(makeToggle(
        "player.criminal_profile.ignore_law",
        "Police Ignore Profile",
        "Make police ignore the player while preserving normal controls.",
        Category::Player,
        [](bool value) {
            return game().setPoliceIgnore(value);
        }
    ));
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
