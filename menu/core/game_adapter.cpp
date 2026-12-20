#include "game_adapter.h"

#include <algorithm>
#include <cstring>
#include <intrin.h>
#include <cmath>

#include "../../../vicemenu/sdk/inc/main.h"
#include "../../../vicemenu/sdk/inc/natives.h"
#include "../mods/settings-mods/wardrobe.h"

namespace supermenu {

namespace {

constexpr uint32_t kKnownBuild = 1794606036;
constexpr size_t kPinRva = 0x381A110;
constexpr size_t kUnpinRva = 0x205D410;
constexpr uint64_t kVehicleTaskHash = 0xB160382E3F59FF92ull;
constexpr uint64_t kGiveItemAsync = 0xF6B90B9A3B4F8493ull;
constexpr uint32_t kPlayerHealthConfig = 0xBACA8EF9u;
constexpr int kAsPlayerBlockers[] =
    {25, 131, 197, 724};
constexpr int kAsPlayerRanks[] =
    {0, 1, 2, 3, 19, 20, 24, 25, 26, 27,
     29, 30, 31, 32, 33, 35};
constexpr int kAsPlayerRankCount =
    int(sizeof(kAsPlayerRanks) /
        sizeof(kAsPlayerRanks[0]));
constexpr int kAsPlayerBlocking[] =
    {25, 131, 197, 724};

bool memReadable(uint64_t p, size_t n) {
    MEMORY_BASIC_INFORMATION mi{};
    if (p < 0x10000 || p + n < p) return false;
    for (uint64_t q = p & ~0xFFFull; q < p + n; q += 0x1000) {
        if (!VirtualQuery(reinterpret_cast<void*>(q), &mi, sizeof(mi)) ||
            mi.State != MEM_COMMIT ||
            (mi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) ||
            !(mi.Protect & 0xEE)) {
            return false;
        }
    }
    return true;
}

bool memRead(uint64_t p, void* out, size_t n) {
    if (!memReadable(p, n)) return false;
    __try {
        std::memcpy(out, reinterpret_cast<void*>(p), n);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool inGameImage(uint64_t p) {
    auto* base = reinterpret_cast<uint8_t*>(getGameBase());
    if (!base || p < reinterpret_cast<uint64_t>(base)) return false;
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    return p < reinterpret_cast<uint64_t>(base) + nt->OptionalHeader.SizeOfImage;
}

uint8_t* tlsBlockAt(int slot) {
    uint64_t b = 0;
    return memRead(__readgsqword(0x58) + uint64_t(slot) * 8, &b, 8)
        ? reinterpret_cast<uint8_t*>(b)
        : nullptr;
}

uint64_t programViaSlot(int slot) {
    uint8_t* blk = tlsBlockAt(slot);
    uint64_t ctx = 0, vt = 0, f4 = 0;
    if (!blk ||
        !memRead(reinterpret_cast<uint64_t>(blk) + 0x1478, &ctx, 8) || !ctx ||
        !memRead(ctx, &vt, 8) || !inGameImage(vt) ||
        !memRead(vt + 0x20, &f4, 8) || !inGameImage(f4))
        return 0;
    uint64_t prog = 0;
    __try {
        prog = reinterpret_cast<uint64_t(*)(uint64_t)>(f4)(ctx);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
    uint32_t count = 0;
    uint64_t tab = 0;
    if (!prog || !memRead(prog + 0x144, &count, 4) || count == 0 ||
        !memRead(prog + 0x148, &tab, 8) || !memReadable(tab, 24))
        return 0;
    return prog;
}

int g_tlsSlot = -1;

uint64_t currentScriptProgram() {
    if (g_tlsSlot >= 0) {
        if (uint64_t p = programViaSlot(g_tlsSlot))
            return p;
    }
    for (int k = 0; k < 128; ++k) {
        if (uint64_t p = programViaSlot(k)) {
            g_tlsSlot = k;
            return p;
        }
    }
    return 0;
}

uint8_t* currentGameBlock() {
    if (g_tlsSlot < 0)
        currentScriptProgram();
    return g_tlsSlot >= 0 ? tlsBlockAt(g_tlsSlot) : nullptr;
}

uint32_t taskTokenFor(uint64_t typeHash) {
    static uint64_t cachedProg = 0, cachedHash = 0;
    static uint32_t cachedToken = 0;
    uint64_t prog = currentScriptProgram();
    if (prog && prog == cachedProg && typeHash == cachedHash)
        return cachedToken;
    uint32_t count = 0;
    uint64_t tab = 0;
    if (!prog || !memRead(prog + 0x148, &tab, 8) || !memRead(prog + 0x144, &count, 4))
        return 0;
    static uint8_t buf[136 * 4096];
    for (uint32_t i = 0; i < count && i < 64; ++i) {
        struct { uint64_t mod, x; uint32_t base, end; } e{};
        uint64_t recs = 0;
        if (!memRead(tab + i * 24ull, &e, 24) || !memRead(e.mod + 0x30, &recs, 8))
            continue;
        for (uint32_t first = e.base; first < e.end; first += 4096) {
            uint32_t n = e.end - first < 4096 ? e.end - first : 4096;
            if (!memRead(recs + (first - e.base) * 136ull, buf, n * 136ull))
                break;
            for (uint32_t k = 0; k < n; ++k) {
                if (*reinterpret_cast<uint64_t*>(buf + k * 136 + 0x10) == typeHash) {
                    cachedProg = prog;
                    cachedHash = typeHash;
                    cachedToken = first + k;
                    return cachedToken;
                }
            }
        }
    }
    return 0;
}

DWORD callEngineRva(size_t rva, void* a, void* b) {
    auto* base = reinterpret_cast<uint8_t*>(getGameBase());
    if (!base) return 1;
    __try {
        reinterpret_cast<void(*)(void*, void*)>(base + rva)(a, b);
        return 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return GetExceptionCode();
    }
}

uint64_t resolveStrongHandle(uint32_t handle) {
    __try {
        uint8_t* blk = currentGameBlock();
        if (!blk) return 0;
        auto* ctx = *reinterpret_cast<uint8_t**>(blk + 0x1470);
        uint64_t slots = *reinterpret_cast<uint64_t*>(ctx + 0x1610);
        uint32_t stride = *reinterpret_cast<uint32_t*>(ctx + 0x161C);
        uint64_t v = 0;
        if (!memRead(slots + ((handle >> 4) & 0xFFFFFF) * static_cast<uint64_t>(stride), &v, 8))
            return 0;
        return v & 0x00FFFFFFFFFFFFFFull;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

bool waitAsyncTask(uint64_t task) {
    uint64_t holder[4]{};
    if (!memReadable(task, 0x40) ||
        callEngineRva(kPinRva, holder, reinterpret_cast<void*>(task)) ||
        !static_cast<uint32_t>(holder[0])) {
        return false;
    }
    uint64_t q[8]{};
    for (int frame = 0; frame < 90; ++frame) {
        uint64_t at = resolveStrongHandle(static_cast<uint32_t>(holder[0]));
        if (at && memRead(at, q, sizeof(q)) && ((q[2] >> 16) & 0xFF) == 5) {
            callEngineRva(kUnpinRva, holder, nullptr);
            return q[4] == 0;
        }
        WAIT(0);
    }
    return false;
}

bool giveInventoryItemRaw(Ped ped, uint32_t weaponHash, uint64_t landing, uint32_t token) {
    nativeInit(kGiveItemAsync);
    nativePush64(ped.a);
    nativePush64(ped.b);
    nativePush64(0);
    nativePush64(0);
    nativePush64(static_cast<uint64_t>(weaponHash));
    nativePush64(0xFFFFFFFF00000001ull);
    nativePush64(0xE4DF46D5ull << 32);
    nativePush64(landing);
    nativePush64(0);
    nativePush64(static_cast<uint64_t>(token));
    uint64_t* res = nativeCall();
    return res && waitAsyncTask(res[0]);
}

class SdkGameAdapter final : public GameAdapter {
public:
    bool setPlayerInvulnerable(bool enabled) override {
        Ped ped = player();
        if (!ped.valid()) return false;
        ENTITY::SET_ENTITY_INVINCIBLE(ped, enabled);
        ENTITY::SET_ENTITY_CAN_BE_DAMAGED(ped, !enabled);
        return true;
    }

    bool setPlayerStaminaInfinite(bool enabled) override {
        infiniteStamina_ = enabled;
        return player().valid();
    }

    bool setPlayerNoRagdoll(bool enabled) override {
        Ped ped = player();
        if (!ped.valid()) return false;
        PED::SET_PED_CAN_RAGDOLL(ped, !enabled);
        return true;
    }

    bool healPlayer() override {
        Ped ped = player();
        if (!ped.valid()) return false;
        ENTITY::SET_ENTITY_HEALTH(
            ped, ENTITY::GET_ENTITY_MAX_HEALTH(ped, FALSE),
            Entity{}, FALSE, FALSE
        );
        for (int i = 0; i < 6; ++i) {
            const float max = PED::VI_GET_PED_VITAL_MAX(ped, i);
            if (max > 0.f)
                PED::VI_SET_PED_VITAL(ped, max, i);
        }
        return true;
    }

    bool setPlayerVisible(bool visible) override {
        Ped ped = player();
        if (!ped.valid()) return false;
        ENTITY::SET_ENTITY_VISIBLE(ped, visible);
        return true;
    }

    bool setPlayerFrozen(bool frozen) override {
        Ped ped = player();
        if (!ped.valid()) return false;
        ENTITY::FREEZE_ENTITY_POSITION(ped, frozen);
        return true;
    }

    bool setNoclip(bool enabled) override {
        if (enabled) {
            Entity ent = player();
            if (!ent.valid())
                return false;
            Vehicle vehicle = currentVehicle();
            if (vehicle.valid())
                ent = vehicle;
            noclipEntity_ = ent;
            noclipPed_ = player();
            noclipPosition_ =
                ENTITY::GET_ENTITY_COORDS(ent, TRUE);
            ENTITY::SET_ENTITY_COLLISION(
                ent, FALSE, FALSE, FALSE
            );
            ENTITY::FREEZE_ENTITY_POSITION(ent, TRUE);
            ENTITY::SET_ENTITY_INVINCIBLE(ent, TRUE);
        } else {
            if (noclipEntity_.valid()) {
                ENTITY::RESET_ENTITY_ALPHA(noclipEntity_);
                ENTITY::SET_ENTITY_COLLISION(
                    noclipEntity_, TRUE, TRUE, FALSE
                );
                ENTITY::FREEZE_ENTITY_POSITION(
                    noclipEntity_, FALSE
                );
                ENTITY::SET_ENTITY_VELOCITY(
                    noclipEntity_,
                    Vector3{0.f, 0.f, 0.f, 0.f}
                );
            }
            if (noclipPed_.valid())
                ENTITY::RESET_ENTITY_ALPHA(noclipPed_);
            noclipEntity_ = Entity{};
            noclipPed_ = Ped{};
        }
        noclipEnabled_ = enabled;
        return true;
    }

    bool setNoclipSpeed(float metersPerSecond) override {
        noclipSpeed_ = std::clamp(
            metersPerSecond, 1.f, 50.f
        );
        return true;
    }

    bool setShootAnywhere(bool enabled) override {
        shootAnywhere_ = enabled;
        Ped ped = player();
        if (!ped.valid())
            return false;
        PLAYER::DISABLE_PLAYER_FIRING(
            static_cast<Any>(ped.a),
            enabled ? FALSE : TRUE
        );
        PLAYER::DISABLE_PLAYER_FIRING(
            PLAYER::GET_PLAYER_INDEX(),
            enabled ? FALSE : TRUE
        );
        if (!enabled)
            return true;
        ENTITY::SET_ENTITY_HAS_GRAVITY(ped, TRUE);
        return true;
    }

    bool setPlayerAlpha(int alpha) override {
        Ped ped = player();
        if (!ped.valid()) return false;
        ENTITY::SET_ENTITY_ALPHA(ped, alpha, FALSE);
        return true;
    }

    bool clearWanted() override {
        Ped ped = player();
        if (!ped.valid()) return false;
        PLAYER::CLEAR_PLAYER_WANTED_LEVEL(ped);
        return true;
    }

    bool setNeverWanted(bool enabled) override {
        Ped ped = player();
        if (!ped.valid()) return false;
        neverWanted_ = enabled;
        PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(ped, enabled);
        PLAYER::SET_MAX_WANTED_LEVEL(enabled ? 0 : 5);
        if (enabled)
            PLAYER::CLEAR_PLAYER_WANTED_LEVEL(ped);
        return true;
    }

    bool setWantedLevel(int level) override {
        Ped ped = player();
        if (!ped.valid())
            return false;
        level = std::clamp(level, 0, 5);
        if (level == 0) {
            PLAYER::CLEAR_PLAYER_WANTED_LEVEL(ped);
            return true;
        }
        PLAYER::SET_MAX_WANTED_LEVEL(5);
        PLAYER::VI_RAISE_PLAYER_WANTED_LEVEL(ped, level);
        return true;
    }

    bool setPoliceIgnore(bool enabled) override {
        Ped ped = player();
        if (!ped.valid())
            return false;
        PLAYER::SET_POLICE_IGNORE_PLAYER(ped, enabled);
        return true;
    }

    bool setInfiniteAmmo(bool enabled) override {
        Ped ped = player();
        if (!ped.valid()) return false;
        infiniteAmmo_ = enabled;
        WEAPON::SET_PED_INFINITE_AMMO_CLIP(ped, enabled);
        return true;
    }

    bool giveWeapon(uint32_t weaponHash) override {
        Ped ped = player();
        if (!ped.valid())
            return false;

        if (!WEAPON::IS_WEAPON_VALID(weaponHash)) {
            showNotification("Not a valid weapon");
            return false;
        }

        if (WEAPON::IS_WEAPON_MELEE_WEAPON(weaponHash))
            return false;

        const uint32_t token = taskTokenFor(kVehicleTaskHash);
        if (token && nativeExists(kGiveItemAsync)) {
            if (giveInventoryItemRaw(ped, weaponHash, 0, token)) {
                bool carrying = false;
                for (int i = 0; i < 30; ++i) {
                    if (vh::invoke<BOOL>(0x2BD74AAD0D65E791ull,
                            ped, static_cast<Hash>(weaponHash))) {
                        carrying = true;
                        break;
                    }
                    WAIT(0);
                }

                if (!carrying) {
                    giveInventoryItemRaw(
                        ped, weaponHash,
                        1ull | (2ull << 32),
                        token
                    );
                    for (int i = 0; i < 30; ++i) {
                        if (vh::invoke<BOOL>(
                                0x2BD74AAD0D65E791ull,
                                ped,
                                static_cast<Hash>(weaponHash))) {
                            carrying = true;
                            break;
                        }
                        WAIT(0);
                    }
                }

                if (carrying) {
                    WEAPON::SET_CURRENT_PED_WEAPON(
                        ped,
                        static_cast<Hash>(weaponHash),
                        TRUE,
                        0,
                        FALSE,
                        FALSE,
                        0
                    );
                    Hash ammoType =
                        WEAPON::GET_PED_AMMO_TYPE_FROM_WEAPON(
                            ped,
                            static_cast<Hash>(weaponHash)
                        );
                    int maxAmmo = 0;
                    if (WEAPON::GET_MAX_AMMO(
                            ped,
                            reinterpret_cast<Any>(&maxAmmo),
                            static_cast<Hash>(weaponHash))) {
                        WEAPON::SET_PED_AMMO_BY_TYPE(
                            ped,
                            ammoType,
                            maxAmmo > 0 ? maxAmmo : 9999,
                            0
                        );
                    }
                    showNotification("Weapon added to inventory");
                    return true;
                }
            }
        }

        showNotification("Weapon give task unavailable");
        return false;
    }

    bool giveLoadout(int index) override {
        static const char* loadouts[] = {
            "LOADOUT_CHEAT_BASIC_WEAPONS",
            "LOADOUT_CHEAT_GUNSLINGER_WEAPONS",
            "LOADOUT_CHEAT_HEAVY_WEAPONS",
            "LOADOUT_CHEAT_STEALTH_WEAPONS"
        };
        Ped ped = player();
        if (!ped.valid() || index < 0 || index >= 4)
            return false;
        WEAPON::_GIVE_WEAPON_COLLECTION_TO_PED(
            ped,
            joaat(loadouts[index]),
            joaat("loadout")
        );
        return true;
    }

    bool setGravity(bool enabled) override {
        Ped ped = player();
        if (!ped.valid()) return false;
        PED::SET_PED_GRAVITY(ped, enabled);
        ENTITY::SET_ENTITY_HAS_GRAVITY(ped, enabled);
        return true;
    }

    bool duplicateVehicle() override {
        Vehicle current = currentVehicle();
        if (!current.valid()) return false;
        const uint64_t model =
            vh::invoke<uint64_t>(
                0x6DEF2C9A2589560Cull, current
            );
        Vector3 position =
            ENTITY::GET_ENTITY_COORDS(current, TRUE);
        position.x += 3.f;
        position.y += 3.f;
        Vehicle copy{};
        return spawnVehicle(
            model,
            position,
            ENTITY::GET_ENTITY_HEADING(current),
            &copy
        );
    }

    bool spawnVehicleByKey(uint64_t modelKey) override {
        if (!vh::invoke<BOOL>(
                0xF848F103C6D37271ull, modelKey))
            return false;

        vh::invoke<void>(
            0x9DB903CF05D701C5ull, modelKey, TRUE
        );
        for (int i = 0; i < 100; ++i) {
            if (vh::invoke<BOOL>(
                    0x622A2E49ED7C4747ull, modelKey))
                break;
            WAIT(50);
        }
        if (!vh::invoke<BOOL>(
                0x622A2E49ED7C4747ull, modelKey))
            return false;

        Ped ped = player();
        if (!ped.valid()) return false;
        Vector3 position =
            ENTITY::GET_ENTITY_COORDS(ped, TRUE);
        Vector3 forward =
            ENTITY::GET_ENTITY_FORWARD_VECTOR(ped);
        position.x += forward.x * 6.f;
        position.y += forward.y * 6.f;

        float ground = position.z;
        Vector3 normal{};
        Vector3 probe = position;
        probe.z = 1000.f;
        if (MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(
                probe,
                reinterpret_cast<Any>(&ground),
                reinterpret_cast<Any>(&normal))) {
            position.z = ground + 0.5f;
        }

        Vehicle vehicle{};
        const BOOL created = spawnVehicle(
            modelKey,
            position,
            ENTITY::GET_ENTITY_HEADING(ped),
            &vehicle
        );
        vh::invoke<void>(
            0xD742B065B5269106ull, modelKey
        );
        if (!created || !vehicle.valid())
            return false;

        ENTITY::SET_ENTITY_VISIBLE(vehicle, TRUE);
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(
            vehicle, TRUE, TRUE
        );
        PED::SET_PED_INTO_VEHICLE(ped, vehicle, -1);
        return true;
    }

    bool spawnPedByKey(uint64_t modelKey) override {
        Ped playerPed = player();
        if (!playerPed.valid())
            return false;

        if (!vh::invoke<BOOL>(
                0xF848F103C6D37271ull, modelKey))
            return false;

        vh::invoke<void>(
            0x9DB903CF05D701C5ull, modelKey, TRUE
        );
        bool loaded = false;
        for (int i = 0; i < 100; ++i) {
            if (vh::invoke<BOOL>(
                    0x622A2E49ED7C4747ull, modelKey)) {
                loaded = true;
                break;
            }
            WAIT(50);
        }
        if (!loaded)
            return false;

        Vector3 position =
            ENTITY::GET_ENTITY_COORDS(playerPed, TRUE);
        Vector3 forward =
            ENTITY::GET_ENTITY_FORWARD_VECTOR(playerPed);
        position.x += forward.x * 3.f;
        position.y += forward.y * 3.f;
        position.z += 0.5f;

        Ped spawned{};
        const BOOL created = spawnPed(
            modelKey,
            position,
            ENTITY::GET_ENTITY_HEADING(playerPed),
            &spawned
        );
        vh::invoke<void>(
            0xD742B065B5269106ull, modelKey
        );
        if (!created || !spawned.valid())
            return false;

        ENTITY::SET_ENTITY_VISIBLE(spawned, TRUE);
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(
            spawned, TRUE, TRUE
        );
        PED::SET_PED_KEEP_TASK(spawned, TRUE);
        PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(spawned, TRUE);
        return true;
    }

    bool transformPlayerByKey(uint64_t modelKey) override {
        Ped current = player();
        if (!current.valid())
            return false;

        if (!controlledPlayer_.valid()) {
            originalRelationshipGroup_ =
                PED::GET_PED_RELATIONSHIP_GROUP_HASH(current);
            originalRelationshipHome_ =
                PED::GET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH(current);
            originalPersonality_ =
                PED::_GET_PED_INTERACTION_PERSONALITY(current);
            originalBrawlingStyle_ =
                PED::_GET_PED_BRAWLING_STYLE(current);
            originalMaxHealth_ =
                ENTITY::GET_ENTITY_MAX_HEALTH(current, FALSE);
            originalHealth_ =
                ENTITY::GET_ENTITY_HEALTH(current);
            for (int i = 0; i < kAsPlayerRankCount; ++i) {
                originalRanks_[i] =
                    ATTRIBUTE::GET_ATTRIBUTE_RANK(
                        current,
                        kAsPlayerRanks[i]
                    );
            }
            for (int i = 0; i < 4; ++i)
                originalBlockingFlags_[i] =
                    PED::GET_PED_CONFIG_FLAG(
                        current,
                        kAsPlayerBlockers[i]
                    ) != FALSE;
            Hash weaponHash = 0;
            WEAPON::GET_CURRENT_PED_WEAPON(
                current,
                reinterpret_cast<Any>(&weaponHash),
                0,
                FALSE
            );
            originalWeaponHash_ =
                static_cast<uint32_t>(weaponHash);
        }

        // True when you are still your real character (not yet an animal)
        const bool firstTransform = !controlledPlayer_.valid();

        const uint64_t currentModel =
            ENTITY::GET_ENTITY_MODEL(current);
        if (!controlledPlayer_.valid()) {
            originalPlayer_ = current;
            originalModelKey_ = currentModel;
                originalVehicle_ = currentVehicle();
                originalSeat_ =
                    originalVehicle_.valid()
                        ? PED::GET_SEAT_PED_IS_USING(current)
                        : -1;
            captureAppearanceSnapshot();
            originalCharacterHash_ =
                PERSCHAR::VI_GET_PERSCHAR_CHARACTER_HASH(current);
            originalOutfitHash_ =
                PERSCHAR::_GET_PERSCHAR_OUTFIT(
                    originalCharacterHash_
                );
            originalPosition_ =
                ENTITY::GET_ENTITY_COORDS(current, TRUE);
            originalHeading_ =
                ENTITY::GET_ENTITY_HEADING(current);
            originalHealth_ =
                ENTITY::GET_ENTITY_HEALTH(current);
            originalWantedLevel_ =
                PLAYER::GET_PLAYER_WANTED_LEVEL(
                    current
                );
            snapshotReady_ = true;
            appearanceSnapshotReady_ =
                captureAppearanceSnapshot();
            appearanceRestored_ = false;
        }

        if (!vh::invoke<BOOL>(
                0xF848F103C6D37271ull, modelKey) ||
            !vh::invoke<BOOL>(
                0x292E82253C0F6216ull, modelKey))
            return false;

        if (!originalPlayer_.valid())
            originalPlayer_ = current;

        Vehicle currentVehicleBefore = currentVehicle();
        Vector3 position =
            ENTITY::GET_ENTITY_COORDS(current, TRUE);
        const float heading =
            ENTITY::GET_ENTITY_HEADING(current);
        position.z += 0.5f;

        vh::invoke<void>(
            0x9DB903CF05D701C5ull, modelKey, TRUE
        );
        bool loaded = false;
        for (int i = 0; i < 160; ++i) {
            if (vh::invoke<BOOL>(
                    0x622A2E49ED7C4747ull, modelKey)) {
                loaded = true;
                break;
            }
            WAIT(50);
        }
        if (!loaded)
            return false;

        Ped replacement{};
        if (!spawnPed(
                modelKey, position, heading, &replacement) ||
            !replacement.valid()) {
            vh::invoke<void>(
                0xD742B065B5269106ull, modelKey
            );
            return false;
        }

        ENTITY::SET_ENTITY_VISIBLE(replacement, TRUE);
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(
            replacement, TRUE, TRUE
        );
        const BOOL changed =
            _UNNAMED::_0x0AB768C90340657C(
                PLAYER::GET_PLAYER_INDEX(),
                replacement, TRUE, TRUE, TRUE
            );
        vh::invoke<void>(
            0xD742B065B5269106ull, modelKey
        );
        if (!changed) {
            ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(
                reinterpret_cast<Any>(&replacement)
            );
            return false;
        }

        ENTITY::SET_ENTITY_MAX_HEALTH(replacement, 1000);
        ENTITY::SET_ENTITY_HEALTH(
            replacement, 1000, Entity{}, FALSE, FALSE
        );
        if (originalRelationshipGroup_)
            PED::SET_PED_RELATIONSHIP_GROUP_HASH(
                replacement,
                originalRelationshipGroup_
            );
        if (originalRelationshipHome_)
            PED::SET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH(
                replacement,
                originalRelationshipHome_
            );
        if (originalPersonality_)
            PED::_SET_PED_INTERACTION_PERSONALITY(
                replacement,
                originalPersonality_
            );
        if (originalBrawlingStyle_)
            PED::_SET_PED_BRAWLING_STYLE(
                replacement,
                originalBrawlingStyle_
            );
        PED::_SET_PED_HEALTH_CONFIG(
            replacement,
            kPlayerHealthConfig
        );
        for (int i = 0; i < kAsPlayerRankCount; ++i) {
            if (originalRanks_[i] > 0)
                ATTRIBUTE::SET_ATTRIBUTE_BASE_RANK(
                    replacement,
                    kAsPlayerRanks[i],
                    originalRanks_[i]
                );
        }
        for (int i = 0; i < 4; ++i)
            PED::SET_PED_CONFIG_FLAG(
                replacement,
                kAsPlayerBlockers[i],
                FALSE
            );
        if (originalWeaponHash_ != 0 &&
            WEAPON::HAS_PED_GOT_WEAPON(
                replacement,
                static_cast<Hash>(originalWeaponHash_),
                0,
                FALSE
            )) {
            WEAPON::SET_CURRENT_PED_WEAPON(
                replacement,
                static_cast<Hash>(originalWeaponHash_),
                TRUE,
                0,
                FALSE,
                FALSE,
                0
            );
        }
        PED::SET_PED_CAN_RAGDOLL(replacement, TRUE);
        PED::SET_PED_COMBAT_MOVEMENT(replacement, 2);
        PED::SET_PED_KEEP_TASK(replacement, TRUE);
        PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(replacement, TRUE);
        PED::SET_PED_CONFIG_FLAG(replacement, 3, TRUE);
        PED::SET_PED_CONFIG_FLAG(replacement, 27, TRUE);
        PED::SET_PED_CONFIG_FLAG(replacement, 42, TRUE);
        PED::SET_PED_CONFIG_FLAG(replacement, 337, TRUE);
        PED::SET_PED_COMBAT_ATTRIBUTES(replacement, 46, TRUE);
        PED::SET_PED_COMBAT_ATTRIBUTES(replacement, 5, FALSE);
        if (firstTransform) {
            // Keep the original ped live and available for restoration.
            ENTITY::SET_ENTITY_VISIBLE(current, TRUE);
            ENTITY::SET_ENTITY_COLLISION(current, TRUE, TRUE, TRUE);
            ENTITY::FREEZE_ENTITY_POSITION(current, FALSE);

            // Protect it while you play as the animal, so the game cannot
            // remove or kill it. Your outfit and weapons live on this ped.
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(current, TRUE, TRUE);
            ENTITY::SET_ENTITY_INVINCIBLE(current, TRUE);
            ENTITY::SET_ENTITY_CAN_BE_DAMAGED(current, FALSE);
            PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(current, TRUE);
            PED::SET_PED_KEEP_TASK(current, TRUE);
        } else if (current != originalPlayer_) {
            // Switching from one animal to another: clean up the old animal
            ENTITY::SET_ENTITY_VISIBLE(current, FALSE);
            ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(
                reinterpret_cast<Any>(&current)
            );
        }
        if (currentVehicleBefore.valid())
            PED::SET_PED_INTO_VEHICLE(
                replacement, currentVehicleBefore, -1
            );
        controlledPlayer_ = replacement;
        return true;
    }

    bool restoreOriginalModel(uint64_t modelKey) override {
        Ped replacement = controlledPlayer_.valid()
            ? controlledPlayer_
            : player();
        Vector3 position =
            snapshotReady_
                ? originalPosition_
                : replacement.valid()
                    ? ENTITY::GET_ENTITY_COORDS(replacement, TRUE)
                    : Vector3{0.f, 0.f, 0.f, 0.f};
        const float heading =
            snapshotReady_
                ? originalHeading_
                : replacement.valid()
                    ? ENTITY::GET_ENTITY_HEADING(replacement)
                    : 0.f;
        Vehicle restoreVehicle =
            originalVehicle_.valid()
                ? originalVehicle_
                : replacement.valid()
                    ? this->currentVehicle()
                    : Vehicle{};

        if (!vh::invoke<BOOL>(
                0xF848F103C6D37271ull, modelKey))
            return false;
        vh::invoke<void>(
            0x9DB903CF05D701C5ull, modelKey, TRUE
        );
        bool loaded = false;
        for (int i = 0; i < 100; ++i) {
            if (vh::invoke<BOOL>(
                    0x622A2E49ED7C4747ull, modelKey)) {
                loaded = true;
                break;
            }
            WAIT(50);
        }
        if (!loaded)
            return false;

        Ped restored{};
        if (!spawnPed(
                modelKey, position, heading, &restored) ||
            !restored.valid())
            return false;

        BOOL changed = FALSE;
        for (int attempt = 0; attempt < 3 && !changed; ++attempt) {
            changed = _UNNAMED::_0x0AB768C90340657C(
                PLAYER::GET_PLAYER_INDEX(),
                restored,
                TRUE,
                attempt != 1,
                attempt != 2
            );
            if (!changed)
                WAIT(50);
        }
        if (!changed) {
            ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(
                reinterpret_cast<Any>(&restored)
            );
            vh::invoke<void>(
                0xD742B065B5269106ull, modelKey
            );
            return false;
        }

        ENTITY::SET_ENTITY_VISIBLE(restored, TRUE);
        ENTITY::SET_ENTITY_COLLISION(restored, TRUE, TRUE, TRUE);
        ENTITY::SET_ENTITY_MAX_HEALTH(restored, 1000);
        ENTITY::SET_ENTITY_HEALTH(
            restored,
            snapshotReady_
                ? std::clamp(originalHealth_, 100, 1000)
                : 1000,
            Entity{},
            FALSE,
            FALSE
        );
        restoreCapturedAppearance(restored);
        if (restoreVehicle.valid())
            PED::SET_PED_INTO_VEHICLE(
                restored,
                restoreVehicle,
                originalSeat_ >= 0 ? originalSeat_ : -1
            );
        if (snapshotReady_)
            PLAYER::SET_MAX_WANTED_LEVEL(5);

        if (replacement.valid() &&
            replacement != restored &&
            ENTITY::DOES_ENTITY_EXIST(replacement)) {
            ENTITY::SET_ENTITY_VISIBLE(replacement, FALSE);
            ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(
                reinterpret_cast<Any>(&replacement)
            );
        }
        if (originalPlayer_.valid() &&
            originalPlayer_ != restored &&
            originalPlayer_ != replacement &&
            ENTITY::DOES_ENTITY_EXIST(originalPlayer_)) {
            ENTITY::SET_ENTITY_INVINCIBLE(originalPlayer_, FALSE);
            ENTITY::SET_ENTITY_VISIBLE(originalPlayer_, FALSE);
            ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(
                reinterpret_cast<Any>(&originalPlayer_)
            );
        }
        controlledPlayer_ = Ped{};
        originalPlayer_ = restored;
        originalModelKey_ = modelKey;
        originalVehicle_ = Vehicle{};
        originalSeat_ = -1;
        snapshotReady_ = false;
        vh::invoke<void>(
            0xD742B065B5269106ull, modelKey
        );
        return !appearanceSnapshotReady_ ||
            appearanceRestored_;
    }

    bool restoreOriginalPlayerAtStart() override {
        revertToStart_ = true;
        const bool restored = restoreOriginalPlayer();
        revertToStart_ = false;
        return restored;
    }

    bool restoreOriginalPlayer() override {
        Ped replacement = controlledPlayer_.valid()
            ? controlledPlayer_
            : player();

        if (!originalPlayer_.valid() ||
            !ENTITY::DOES_ENTITY_EXIST(originalPlayer_))
        {
            if (snapshotReady_ &&
                originalModelKey_ != 0) {
                return restoreOriginalModel(originalModelKey_);
            }
            controlledPlayer_ = Ped{};
            return false;
        }

        Vector3 position =
            (snapshotReady_ && revertToStart_)
                ? originalPosition_
                : replacement.valid()
                ? ENTITY::GET_ENTITY_COORDS(replacement, TRUE)
                : ENTITY::GET_ENTITY_COORDS(originalPlayer_, TRUE);
        const float heading =
            (snapshotReady_ && revertToStart_)
                ? originalHeading_
                : replacement.valid()
                ? ENTITY::GET_ENTITY_HEADING(replacement)
                : ENTITY::GET_ENTITY_HEADING(originalPlayer_);
        Vehicle restoreVehicle =
            originalVehicle_.valid()
                ? originalVehicle_
                : replacement.valid()
                    ? this->currentVehicle()
                    : Vehicle{};

        ENTITY::SET_ENTITY_VISIBLE(originalPlayer_, TRUE);
        ENTITY::SET_ENTITY_COLLISION(
            originalPlayer_, TRUE, TRUE, TRUE
        );
        ENTITY::FREEZE_ENTITY_POSITION(
            originalPlayer_, FALSE
        );
        ENTITY::SET_ENTITY_INVINCIBLE(
            originalPlayer_, FALSE
        );
        ENTITY::SET_ENTITY_CAN_BE_DAMAGED(
            originalPlayer_, TRUE
        );
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(
            originalPlayer_,
            Vector3{position.x, position.y, position.z, 0.f},
            FALSE,
            FALSE,
            FALSE,
            0.f
        );
        ENTITY::SET_ENTITY_HEADING(originalPlayer_, heading);

        BOOL changed = FALSE;
        for (int attempt = 0; attempt < 3 && !changed; ++attempt) {
            if (attempt == 0) {
                changed = _UNNAMED::_0x0AB768C90340657C(
                    PLAYER::GET_PLAYER_INDEX(),
                    originalPlayer_, TRUE, TRUE, TRUE
                );
            } else if (attempt == 1) {
                changed = _UNNAMED::_0x0AB768C90340657C(
                    PLAYER::GET_PLAYER_INDEX(),
                    originalPlayer_, TRUE, FALSE, TRUE
                );
            } else {
                changed = _UNNAMED::_0x0AB768C90340657C(
                    PLAYER::GET_PLAYER_INDEX(),
                    originalPlayer_, TRUE, FALSE, FALSE
                );
            }
            if (!changed) {
                WAIT(50);
                ENTITY::SET_ENTITY_VISIBLE(originalPlayer_, TRUE);
                ENTITY::SET_ENTITY_COLLISION(
                    originalPlayer_, TRUE, TRUE, TRUE
                );
            }
        }
        if (!changed) {
            const BOOL emergency =
                _UNNAMED::_0x0AB768C90340657C(
                    PLAYER::GET_PLAYER_INDEX(),
                    originalPlayer_, FALSE, TRUE, FALSE
                );
            changed = emergency;
        }
        if (!changed) {
            controlledPlayer_ = Ped{};
            originalPlayer_ = Ped{};
            return false;
        }

        ENTITY::SET_ENTITY_VISIBLE(originalPlayer_, TRUE);
        ENTITY::SET_ENTITY_COLLISION(
            originalPlayer_, TRUE, TRUE, TRUE
        );
        ENTITY::SET_ENTITY_MAX_HEALTH(originalPlayer_, 1000);
        ENTITY::SET_ENTITY_HEALTH(
            originalPlayer_,
            snapshotReady_
                ? std::clamp(originalHealth_, 100, 1000)
                : 1000,
            Entity{}, FALSE, FALSE
        );
        restoreCapturedAppearance(originalPlayer_);
        if (restoreVehicle.valid())
            PED::SET_PED_INTO_VEHICLE(
                originalPlayer_,
                restoreVehicle,
                originalSeat_ >= 0 ? originalSeat_ : -1
            );
        if (originalRelationshipGroup_)
            PED::SET_PED_RELATIONSHIP_GROUP_HASH(
                originalPlayer_,
                originalRelationshipGroup_
            );
        if (originalRelationshipHome_)
            PED::SET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH(
                originalPlayer_,
                originalRelationshipHome_
            );
        if (originalPersonality_)
            PED::_SET_PED_INTERACTION_PERSONALITY(
                originalPlayer_,
                originalPersonality_
            );
        if (originalBrawlingStyle_)
            PED::_SET_PED_BRAWLING_STYLE(
                originalPlayer_,
                originalBrawlingStyle_
            );
        for (int i = 0; i < kAsPlayerRankCount; ++i) {
            if (originalRanks_[i] > 0)
                ATTRIBUTE::SET_ATTRIBUTE_BASE_RANK(
                    originalPlayer_,
                    kAsPlayerRanks[i],
                    originalRanks_[i]
                );
        }
        if (snapshotReady_) {
            if (originalWantedLevel_ > 0) {
                PLAYER::SET_MAX_WANTED_LEVEL(5);
                PLAYER::VI_RAISE_PLAYER_WANTED_LEVEL(
                    originalPlayer_,
                    std::clamp(originalWantedLevel_, 1, 5)
                );
            } else {
                PLAYER::CLEAR_PLAYER_WANTED_LEVEL(
                    originalPlayer_
                );
            }
        }

        if (replacement.valid() &&
            replacement != originalPlayer_ &&
            ENTITY::DOES_ENTITY_EXIST(replacement)) {
            ENTITY::SET_ENTITY_VISIBLE(replacement, FALSE);
            ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(
                reinterpret_cast<Any>(&replacement)
            );
        }
        controlledPlayer_ = Ped{};
        originalPlayer_ = Ped{};
        snapshotReady_ = false;
        originalVehicle_ = Vehicle{};
        originalSeat_ = -1;
        return changed &&
            (!appearanceSnapshotReady_ || appearanceRestored_);
    }

    bool animalJump() override {
        Ped ped = player();
        if (!ped.valid() || !ENTITY::GET_IS_ANIMAL(ped))
            return false;
        TASK::TASK_JUMP(ped, TRUE);
        return true;
    }

    bool animalBark() override {
        Ped ped = player();
        if (!ped.valid() || !ENTITY::GET_IS_ANIMAL(ped))
            return false;
        TASK::TASK_BARK(ped, ped, FALSE);
        return true;
    }

    bool animalWarn() override {
        Ped ped = player();
        if (!ped.valid() || !ENTITY::GET_IS_ANIMAL(ped))
            return false;
        TASK::TASK_COMBAT_ANIMAL_WARN(ped, ped, 1500);
        return true;
    }

    bool animalFly() override {
        Ped ped = player();
        if (!ped.valid() ||
            !ENTITY::GET_IS_ANIMAL(ped) ||
            !ENTITY::_GET_IS_BIRD(ped))
            return false;
        Vector3 position =
            ENTITY::GET_ENTITY_COORDS(ped, TRUE);
        Vector3 forward =
            ENTITY::GET_ENTITY_FORWARD_VECTOR(ped);
        position.x += forward.x * 12.f;
        position.y += forward.y * 12.f;
        position.z += 6.f;
        TASK::TASK_FLY_TO_COORD(
            ped, 8.f, position, TRUE, TRUE
        );
        return true;
    }

    bool startAutoDriveWaypoint() override {
        if (!HUD::IS_WAYPOINT_ACTIVE())
            return false;
        autoDriveVehicle_ = currentVehicle();
        if (!autoDriveVehicle_.valid())
            return false;

        Ped ped = player();
        autoDrive_ = true;
        autoDriveTarget_ = MAP::_GET_WAYPOINT_COORDS();
        autoDriveModeCruise_ = false;
        autoDriveLastRetry_ = GetTickCount64();
        autoDriveRetryPosition_ =
            ENTITY::GET_ENTITY_COORDS(autoDriveVehicle_, TRUE);
        PED::SET_DRIVER_ABILITY(ped, 1.f);
        issueAutoDriveTask();
        return true;
    }

    bool startAutoDriveCruise() override {
        autoDriveVehicle_ = currentVehicle();
        if (!autoDriveVehicle_.valid())
            return false;
        Ped ped = player();
        autoDrive_ = true;
        autoDriveModeCruise_ = true;
        PED::SET_DRIVER_ABILITY(ped, 1.f);
        issueAutoDriveTask();
        return true;
    }

    bool stopAutoDrive() override {
        Ped ped = player();
        autoDrive_ = false;
        autoDriveVehicle_ = Vehicle{};
        if (ped.valid())
            TASK::CLEAR_PED_TASKS(ped, FALSE, FALSE);
        return true;
    }

    bool setAutoDriveSpeed(float kilometersPerHour) override {
        autoDriveSpeed_ = std::clamp(
            kilometersPerHour, 30.f, 200.f
        );
        Ped ped = player();
        if (autoDrive_ && ped.valid()) {
            TASK::SET_DRIVE_TASK_CRUISE_SPEED(
                ped, autoDriveSpeed_ / 3.6f
            );
        }
        return true;
    }

    bool setAutoDriveStyle(int style) override {
        if (style < 0 || style > 3)
            return false;
        autoDriveStyleIndex_ = style;
        static constexpr int styles[] = {
            786603,
            786468,
            (1074528293 | 256 | 512 | 2097152),
            (786468 | 256 | 512 | 2097152 | 4194304)
        };
        static constexpr float aggression[] = {
            0.f, 0.5f, 1.f, 1.f
        };
        Ped ped = player();
        if (autoDrive_ && ped.valid()) {
            TASK::SET_DRIVE_TASK_DRIVING_STYLE(
                ped, styles[autoDriveStyleIndex_]
            );
            PED::SET_DRIVER_AGGRESSIVENESS(
                ped, aggression[autoDriveStyleIndex_]
            );
            issueAutoDriveTask();
        }
        return true;
    }

    bool cleanPlayer() override {
        Ped ped = player();
        if (!ped.valid()) return false;
        PED::CLEAR_PED_BLOOD_DAMAGE(ped);
        PED::_SET_PED_DAMAGE_CLEANLINESS(ped, 0);
        PED::_SET_PED_WETNESS_AMOUNT(ped, 0.f);
        return true;
    }

    bool setPlayerPosition(float x, float y, float z) override {
        Ped ped = player();
        if (!ped.valid()) return false;
        ENTITY::SET_ENTITY_COORDS(
            ped, Vector3{x, y, z, 0.f},
            FALSE, FALSE, FALSE, FALSE, -1.f
        );
        return true;
    }

    bool teleportWaypoint() override {
        if (!HUD::IS_WAYPOINT_ACTIVE())
            return false;
        teleportDestination_ = MAP::_GET_WAYPOINT_COORDS();
        teleportDeadline_ = GetTickCount64() + 5000;
        teleportPending_ = true;
        STREAMING::REQUEST_COLLISION_AT_COORD(Vector3{
            teleportDestination_.x,
            teleportDestination_.y,
            800.f,
            0.f
        });
        return setPlayerPosition(
            teleportDestination_.x,
            teleportDestination_.y,
            800.f
        );
    }

    bool repairVehicle() override {
        Vehicle vehicle = currentVehicle();
        if (!vehicle.valid()) return false;
        VEHICLE::SET_VEHICLE_FIXED(vehicle);
        VEHICLE::SET_VEHICLE_ENGINE_HEALTH(vehicle, 1000.f);
        VEHICLE::SET_VEHICLE_BODY_HEALTH(vehicle, 1000.f);
        VEHICLE::SET_VEHICLE_PETROL_TANK_HEALTH(vehicle, 1000.f);
        return true;
    }

    bool cleanVehicle() override {
        Vehicle vehicle = currentVehicle();
        if (!vehicle.valid()) return false;
        VEHICLE::SET_VEHICLE_DIRT_LEVEL(vehicle, 0.f);
        return true;
    }

    bool flipVehicle() override {
        Vehicle vehicle = currentVehicle();
        if (!vehicle.valid()) return false;
        Vector3 position = ENTITY::GET_ENTITY_COORDS(vehicle, TRUE);
        ENTITY::SET_ENTITY_ROTATION(
            vehicle,
            Vector3{0.f, 0.f, ENTITY::GET_ENTITY_HEADING(vehicle), 0.f},
            2, TRUE
        );
        ENTITY::SET_ENTITY_COORDS(
            vehicle, Vector3{position.x, position.y, position.z + 1.f, 0.f},
            FALSE, FALSE, FALSE, FALSE, -1.f
        );
        return true;
    }

    bool setVehicleInvulnerable(bool enabled) override {
        Vehicle vehicle = currentVehicle();
        if (!vehicle.valid()) return false;
        ENTITY::SET_ENTITY_INVINCIBLE(vehicle, enabled);
        ENTITY::SET_ENTITY_CAN_BE_DAMAGED(vehicle, !enabled);
        vehicleInvulnerable_ = enabled;
        return true;
    }

    bool setVehicleVisible(bool visible) override {
        Vehicle vehicle = currentVehicle();
        if (!vehicle.valid()) return false;
        ENTITY::SET_ENTITY_VISIBLE(vehicle, visible);
        return true;
    }

    bool setVehicleGravity(bool enabled) override {
        Vehicle vehicle = currentVehicle();
        if (!vehicle.valid()) return false;
        VEHICLE::SET_VEHICLE_GRAVITY(vehicle, enabled);
        return true;
    }

    bool setVehicleLocked(bool enabled) override {
        Vehicle vehicle = currentVehicle();
        if (!vehicle.valid()) return false;
        VEHICLE::SET_VEHICLE_DOORS_LOCKED(
            vehicle, enabled ? 2 : 0
        );
        return true;
    }

    bool setVehicleStrong(bool enabled) override {
        Vehicle vehicle = currentVehicle();
        if (!vehicle.valid()) return false;
        VEHICLE::SET_VEHICLE_STRONG(vehicle, enabled);
        VEHICLE::SET_VEHICLE_HAS_STRONG_AXLES(vehicle, enabled);
        VEHICLE::SET_VEHICLE_TYRES_CAN_BURST(vehicle, !enabled);
        return true;
    }

    bool setVehicleMaxSpeed(float metersPerSecond) override {
        Vehicle vehicle = currentVehicle();
        if (!vehicle.valid()) return false;
        VEHICLE::SET_VEHICLE_MAX_SPEED(vehicle, metersPerSecond);
        return true;
    }

    bool setVehiclePower(float multiplier) override {
        Vehicle vehicle = currentVehicle();
        if (!vehicle.valid()) return false;
        VEHICLE::SET_VEHICLE_CHEAT_POWER_INCREASE(
            vehicle, multiplier
        );
        return true;
    }

    bool setVehicleAcceleration(float multiplier) override {
        Vehicle vehicle = currentVehicle();
        if (!vehicle.valid()) return false;
        VEHICLE::SET_VEHICLE_CHEAT_POWER_INCREASE(
            vehicle, multiplier
        );
        return true;
    }

    bool deleteCurrentVehicle() override {
        Vehicle vehicle = currentVehicle();
        if (!vehicle.valid() || PED::IS_PED_IN_ANY_VEHICLE(
                player(), FALSE, FALSE, FALSE))
            return false;
        ENTITY::DELETE_ENTITY(
            reinterpret_cast<Any>(&vehicle)
        );
        return true;
    }

    bool setPlayerMoveSpeed(float multiplier) override {
        Ped ped = player();
        if (!ped.valid()) return false;
        PED::SET_PED_MOVE_RATE_OVERRIDE(ped, multiplier);
        PED::SET_PED_MAX_MOVE_BLEND_RATIO(ped, multiplier);
        return true;
    }

    bool setPlayerWeaponDamage(float multiplier) override {
        Ped ped = player();
        if (!ped.valid()) return false;
        PED::SET_PED_TO_PLAYER_WEAPON_DAMAGE_MODIFIER(
            ped, multiplier
        );
        return true;
    }

    bool setPlayerAccuracy(int accuracy) override {
        Ped ped = player();
        if (!ped.valid()) return false;
        PED::SET_PED_ACCURACY(ped, accuracy);
        return true;
    }

    bool setWeather(const std::string& weather) override {
        MISC::SET_WEATHER_TYPE(
            joaat(weather.c_str()), TRUE, FALSE, TRUE,
            0.f, FALSE, FALSE
        );
        return true;
    }

    bool setTimeScale(float scale) override {
        MISC::SET_TIME_SCALE(scale);
        return true;
    }

    bool setClock(int hour, int minute) override {
        CLOCK::SET_CLOCK_TIME(hour, minute, 0, FALSE);
        return true;
    }

    void tick() override {
        Ped ped = player();
        if (!ped.valid()) return;
        if (shootAnywhere_)
            tickShootAnywhere(ped);
        tickNoclip(ped);
        if (controlledPlayer_.valid() &&
            ped == controlledPlayer_) {
            PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(ped, TRUE);
            PED::SET_PED_CONFIG_FLAG(ped, 3, TRUE);
            PED::SET_PED_CONFIG_FLAG(ped, 27, TRUE);
            PED::SET_PED_CONFIG_FLAG(ped, 42, TRUE);
            PED::SET_PED_CONFIG_FLAG(ped, 337, TRUE);
            PED::SET_PED_COMBAT_ATTRIBUTES(ped, 46, TRUE);
            PED::SET_PED_COMBAT_ATTRIBUTES(ped, 5, FALSE);
            PED::SET_PED_COMBAT_MOVEMENT(ped, 2);
            PED::SET_PED_KEEP_TASK(ped, TRUE);
            ENTITY::SET_ENTITY_HEALTH(
                ped,
                ENTITY::GET_ENTITY_MAX_HEALTH(ped, FALSE),
                Entity{}, FALSE, FALSE
            );
        }
        tickAutoDrive(ped);
        if (teleportPending_) {
            Vector3 test{
                teleportDestination_.x,
                teleportDestination_.y,
                1000.f,
                0.f
            };
            float ground = 0.f;
            Vector3 normal{};
            if (MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(
                    test,
                    reinterpret_cast<Any>(&ground),
                    reinterpret_cast<Any>(&normal))) {
                setPlayerPosition(
                    teleportDestination_.x,
                    teleportDestination_.y,
                    ground + 1.f
                );
                teleportPending_ = false;
            } else if (GetTickCount64() >= teleportDeadline_) {
                setPlayerPosition(
                    teleportDestination_.x,
                    teleportDestination_.y,
                    teleportDestination_.z > 1.f
                        ? teleportDestination_.z + 1.f
                        : 100.f
                );
                teleportPending_ = false;
            }
        }
        if (infiniteStamina_)
            PED::_RESTORE_PED_STAMINA(ped, 100.f);
        if (neverWanted_) {
            PLAYER::CLEAR_PLAYER_WANTED_LEVEL(ped);
            PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(ped, TRUE);
        }
        if (infiniteAmmo_)
            WEAPON::SET_PED_INFINITE_AMMO_CLIP(ped, TRUE);
        if (vehicleInvulnerable_)
            setVehicleInvulnerable(true);
    }

    void reset() override {
        stopAutoDrive();
        setNoclip(false);
        setShootAnywhere(false);
        restoreOriginalPlayer();
        originalVehicle_ = Vehicle{};
        originalSeat_ = -1;
        setPlayerInvulnerable(false);
        setPlayerStaminaInfinite(false);
        setPlayerNoRagdoll(false);
        setPlayerVisible(true);
        setPlayerFrozen(false);
        setNeverWanted(false);
        setInfiniteAmmo(false);
        setVehicleInvulnerable(false);
        setVehicleGravity(true);
        setVehicleLocked(false);
        setVehicleStrong(false);
        setVehiclePower(0.f);
        setVehicleAcceleration(0.f);
        setPlayerMoveSpeed(1.f);
        setPlayerWeaponDamage(1.f);
        setTimeScale(1.f);
    }

private:
    void tickShootAnywhere(Ped ped) {
        PLAYER::DISABLE_PLAYER_FIRING(
            static_cast<Any>(ped.a),
            FALSE
        );
        PLAYER::DISABLE_PLAYER_FIRING(
            PLAYER::GET_PLAYER_INDEX(),
            FALSE
        );
        PED::SET_PED_CONFIG_FLAG(ped, 337, FALSE);
    }

    void tickNoclip(Ped ped) {
        if (!noclipEnabled_)
            return;

        Vehicle vehicle = currentVehicle();
        Entity target =
            vehicle.valid() ? vehicle : ped;
        if (!target.valid()) {
            setNoclip(false);
            return;
        }
        if (target != noclipEntity_) {
            setNoclip(false);
            setNoclip(true);
            return;
        }

        Vector3 rot =
            CAM::GET_GAMEPLAY_CAM_ROT(2);
        const float yaw =
            rot.z * 0.01745329252f;
        const float pitch =
            rot.x * 0.01745329252f;

        float forward = 0.f;
        float side = 0.f;
        float up = 0.f;
        if (GetAsyncKeyState('W') & 0x8000)
            forward += 1.f;
        if (GetAsyncKeyState('S') & 0x8000)
            forward -= 1.f;
        if (GetAsyncKeyState('D') & 0x8000)
            side += 1.f;
        if (GetAsyncKeyState('A') & 0x8000)
            side -= 1.f;
        if ((GetAsyncKeyState(VK_SPACE) & 0x8000) ||
            (GetAsyncKeyState('E') & 0x8000))
            up += 1.f;
        if ((GetAsyncKeyState(VK_CONTROL) & 0x8000) ||
            (GetAsyncKeyState('Q') & 0x8000))
            up -= 1.f;

        static ULONGLONG last = 0;
        const ULONGLONG now = GetTickCount64();
        float dt =
            last == 0
                ? 1.f / 60.f
                : (std::min)(
                    0.05f,
                    float(now - last) / 1000.f
                );
        last = now;
        const float speed =
            noclipSpeed_ *
            ((GetAsyncKeyState(VK_SHIFT) & 0x8000)
                ? 4.f
                : 1.f);

        const float dx =
            -std::sin(yaw) *
                std::cos(pitch) * forward +
            std::cos(yaw) * side;
        const float dy =
            std::cos(yaw) *
                std::cos(pitch) * forward +
            std::sin(yaw) * side;
        const float dz =
            std::sin(pitch) * forward + up;

        noclipPosition_.x += dx * speed * dt;
        noclipPosition_.y += dy * speed * dt;
        noclipPosition_.z += dz * speed * dt;

        ENTITY::SET_ENTITY_COORDS(
            target,
            noclipPosition_,
            FALSE,
            FALSE,
            FALSE,
            FALSE,
            0.f
        );
        ENTITY::SET_ENTITY_HEADING(target, yaw);
        ENTITY::FREEZE_ENTITY_POSITION(target, TRUE);
        ENTITY::SET_ENTITY_COLLISION(
            target, FALSE, FALSE, FALSE
        );
        ENTITY::SET_ENTITY_INVINCIBLE(target, TRUE);
    }

    bool restoreCapturedAppearance(Ped ped) {
        if (!ped.valid())
            return false;

        if (originalCharacterHash_ != 0 &&
            originalOutfitHash_ != 0) {
            PERSCHAR::_SET_PERSCHAR_OUTFIT(
                originalCharacterHash_,
                originalOutfitHash_
            );
        }

        bool outfitRestored = false;
        for (int attempt = 0; attempt < 3; ++attempt) {
            if (restoreAppearanceSnapshot(ped)) {
                outfitRestored = true;
                break;
            }
            WAIT(100);
        }

        // TODO(verify in game): head, face, hair, tattoos and cosmetics
        // require GTA VI-native component APIs not present in this SDK.
        appearanceRestored_ = outfitRestored;
        return appearanceRestored_;
    }

    void hideOriginalIfNeeded(Ped ped) {
        if (!ped.valid() || ped != originalPlayer_)
            return;
        ENTITY::SET_ENTITY_VISIBLE(ped, FALSE);
        ENTITY::SET_ENTITY_COLLISION(
            ped, FALSE, TRUE, FALSE
        );
        ENTITY::FREEZE_ENTITY_POSITION(ped, TRUE);
        ENTITY::SET_ENTITY_INVINCIBLE(ped, TRUE);
        ENTITY::SET_ENTITY_CAN_BE_DAMAGED(ped, FALSE);
    }

    static uint32_t drivingStyle(int index) {
        static constexpr uint32_t styles[] = {
            786603,
            786468,
            (1074528293u | 256u | 512u | 2097152u),
            (786468u | 256u | 512u | 2097152u | 4194304u)
        };
        return styles[std::clamp(index, 0, 3)];
    }

    void issueAutoDriveTask() {
        Ped ped = player();
        if (!autoDrive_ || !ped.valid() ||
            !autoDriveVehicle_.valid())
            return;

        const float speed = autoDriveSpeed_ / 3.6f;
        const uint32_t style =
            drivingStyle(autoDriveStyleIndex_);
        const float aggression =
            autoDriveStyleIndex_ == 0 ? 0.f :
            autoDriveStyleIndex_ == 1 ? 0.5f : 1.f;
        PED::SET_DRIVER_ABILITY(ped, 1.f);
        PED::SET_DRIVER_AGGRESSIVENESS(ped, aggression);

        if (autoDriveModeCruise_) {
            TASK::TASK_VEHICLE_DRIVE_WANDER(
                ped, autoDriveVehicle_, speed, style, FALSE
            );
            return;
        }

        Vector3 roadNode{};
        float heading = 0.f;
        Vector3 target = autoDriveTarget_;
        target.z =
            ENTITY::GET_ENTITY_COORDS(
                autoDriveVehicle_, TRUE
            ).z;

        if (autoDriveStyleIndex_ != 3 &&
            PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(
                target,
                reinterpret_cast<Any>(&roadNode),
                reinterpret_cast<Any>(&heading),
                1,
                120.f,
                FALSE)) {
            target = roadNode;
        }

        TASK::TASK_VEHICLE_DRIVE_TO_COORD(
            ped,
            autoDriveVehicle_,
            target,
            speed,
            1,
            0,
            style,
            7.5f,
            -1.f
        );
        TASK::SET_DRIVE_TASK_DRIVING_STYLE(ped, style);
        TASK::SET_DRIVE_TASK_CRUISE_SPEED(ped, speed);
    }

    void tickAutoDrive(Ped ped) {
        if (!autoDrive_)
            return;

        Vehicle current = PED::GET_VEHICLE_PED_IS_USING(
            ped, FALSE
        );
        if (!current.valid() || current != autoDriveVehicle_) {
            stopAutoDrive();
            return;
        }

        if (!autoDriveModeCruise_ &&
            HUD::IS_WAYPOINT_ACTIVE()) {
            const Vector3 waypoint =
                MAP::_GET_WAYPOINT_COORDS();
            const float dx = waypoint.x - autoDriveTarget_.x;
            const float dy = waypoint.y - autoDriveTarget_.y;
            if ((dx * dx + dy * dy) > 25.f * 25.f) {
                autoDriveTarget_ = waypoint;
                issueAutoDriveTask();
            }
        }

        if (!autoDriveModeCruise_) {
            const Vector3 position =
                ENTITY::GET_ENTITY_COORDS(current, TRUE);
            const float dx =
                position.x - autoDriveTarget_.x;
            const float dy =
                position.y - autoDriveTarget_.y;
            if ((dx * dx + dy * dy) <= 15.f * 15.f) {
                stopAutoDrive();
                return;
            }
        }

        const ULONGLONG now = GetTickCount64();
        if (now - autoDriveLastRetry_ < 8000)
            return;

        const Vector3 position =
            ENTITY::GET_ENTITY_COORDS(current, TRUE);
        const float dx =
            position.x - autoDriveRetryPosition_.x;
        const float dy =
            position.y - autoDriveRetryPosition_.y;
        const float distance2 = dx * dx + dy * dy;
        autoDriveRetryPosition_ = position;
        autoDriveLastRetry_ = now;

        if (distance2 < 2.5f * 2.5f)
            issueAutoDriveTask();
    }

    static Ped player() {
        return PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
    }

    static Vehicle currentVehicle() {
        Ped ped = player();
        return ped.valid()
            ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE)
            : Vehicle{};
    }

    static uint32_t joaat(const char* value) {
        uint32_t hash = 0;
        for (; *value; ++value) {
            char c = *value;
            if (c >= 'A' && c <= 'Z')
                c = char(c - 'A' + 'a');
            hash += static_cast<uint8_t>(c);
            hash += hash << 10;
            hash ^= hash >> 6;
        }
        hash += hash << 3;
        hash ^= hash >> 11;
        hash += hash << 15;
        return hash;
    }

    bool infiniteStamina_ = false;
    bool infiniteAmmo_ = false;
    bool neverWanted_ = false;
    bool vehicleInvulnerable_ = false;
    bool teleportPending_ = false;
    Vector3 teleportDestination_{};
    ULONGLONG teleportDeadline_ = 0;
    bool autoDrive_ = false;
    bool autoDriveModeCruise_ = false;
    Vehicle autoDriveVehicle_{};
    Vector3 autoDriveTarget_{};
    Vector3 autoDriveRetryPosition_{};
    ULONGLONG autoDriveLastRetry_ = 0;
    float autoDriveSpeed_ = 80.f;
    int autoDriveStyleIndex_ = 0;
    Ped originalPlayer_{};
    Ped controlledPlayer_{};
    uint64_t originalModelKey_{};
    Vehicle originalVehicle_{};
    int originalSeat_ = -1;
    uint32_t originalCharacterHash_{};
    uint32_t originalOutfitHash_{};
    bool appearanceRestored_ = false;
    Vector3 originalPosition_{};
    float originalHeading_ = 0.f;
    int originalHealth_ = 1000;
    int originalWantedLevel_ = 0;
    bool snapshotReady_ = false;
    bool revertToStart_ = false;
    bool appearanceSnapshotReady_ = false;
    uint32_t originalRelationshipGroup_ = 0;
    uint32_t originalRelationshipHome_ = 0;
    uint32_t originalPersonality_ = 0;
    uint32_t originalBrawlingStyle_ = 0;
    uint32_t originalWeaponHash_ = 0;
    int originalMaxHealth_ = 1000;
    int originalRanks_[kAsPlayerRankCount] = {};
    bool originalBlockingFlags_[4] = {};
    bool noclipEnabled_ = false;
    bool shootAnywhere_ = false;
    float noclipSpeed_ = 10.f;
    Entity noclipEntity_{};
    Ped noclipPed_{};
    Vector3 noclipPosition_{};
};

SdkGameAdapter instance;

} // namespace

GameAdapter& game() {
    return instance;
}

} // namespace supermenu
