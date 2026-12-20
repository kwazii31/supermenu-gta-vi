#pragma once

#include <string>
#include <cstdint>

namespace supermenu {

class GameAdapter {
public:
    virtual ~GameAdapter() = default;
    virtual bool setPlayerInvulnerable(bool enabled) = 0;
    virtual bool setPlayerStaminaInfinite(bool enabled) = 0;
    virtual bool setPlayerNoRagdoll(bool enabled) = 0;
    virtual bool healPlayer() = 0;
    virtual bool setPlayerVisible(bool visible) = 0;
    virtual bool setPlayerFrozen(bool frozen) = 0;
    virtual bool setNoclip(bool enabled) = 0;
    virtual bool setNoclipSpeed(float metersPerSecond) = 0;
    virtual bool setShootAnywhere(bool enabled) = 0;
    virtual bool setPlayerAlpha(int alpha) = 0;
    virtual bool clearWanted() = 0;
    virtual bool setNeverWanted(bool enabled) = 0;
    virtual bool setWantedLevel(int level) = 0;
    virtual bool setPoliceIgnore(bool enabled) = 0;
    virtual bool setInfiniteAmmo(bool enabled) = 0;
    virtual bool giveWeapon(uint32_t weaponHash) = 0;
    virtual bool giveLoadout(int index) = 0;
    virtual bool setGravity(bool enabled) = 0;
    virtual bool duplicateVehicle() = 0;
    virtual bool spawnVehicleByKey(uint64_t modelKey) = 0;
    virtual bool spawnPedByKey(uint64_t modelKey) = 0;
    virtual bool transformPlayerByKey(uint64_t modelKey) = 0;
    virtual bool restoreOriginalPlayer() = 0;
    // Same as restoreOriginalPlayer(), but returns you to the spot where
    // you first transformed. (Default: same as the normal revert.)
    virtual bool restoreOriginalPlayerAtStart() {
        return restoreOriginalPlayer();
    }
    virtual bool restoreOriginalModel(uint64_t modelKey) = 0;
    virtual bool animalJump() = 0;
    virtual bool animalBark() = 0;
    virtual bool animalWarn() = 0;
    virtual bool animalFly() = 0;
    virtual bool startAutoDriveWaypoint() = 0;
    virtual bool startAutoDriveCruise() = 0;
    virtual bool stopAutoDrive() = 0;
    virtual bool setAutoDriveSpeed(float kilometersPerHour) = 0;
    virtual bool setAutoDriveStyle(int style) = 0;
    virtual bool cleanPlayer() = 0;
    virtual bool setPlayerPosition(float x, float y, float z) = 0;
    virtual bool teleportWaypoint() = 0;
    virtual bool repairVehicle() = 0;
    virtual bool cleanVehicle() = 0;
    virtual bool flipVehicle() = 0;
    virtual bool setVehicleInvulnerable(bool enabled) = 0;
    virtual bool setVehicleVisible(bool visible) = 0;
    virtual bool setVehicleGravity(bool enabled) = 0;
    virtual bool setVehicleLocked(bool enabled) = 0;
    virtual bool setVehicleStrong(bool enabled) = 0;
    virtual bool setVehicleMaxSpeed(float metersPerSecond) = 0;
    virtual bool setVehiclePower(float multiplier) = 0;
    virtual bool setVehicleAcceleration(float multiplier) = 0;
    virtual bool deleteCurrentVehicle() = 0;
    virtual bool setPlayerMoveSpeed(float multiplier) = 0;
    virtual bool setPlayerWeaponDamage(float multiplier) = 0;
    virtual bool setPlayerAccuracy(int accuracy) = 0;
    virtual bool setWeather(const std::string& weather) = 0;
    virtual bool setTimeScale(float scale) = 0;
    virtual bool setClock(int hour, int minute) = 0;
    virtual void tick() = 0;
    virtual void reset() = 0;
};

GameAdapter& game();

} // namespace supermenu
