#pragma once

#include <cstdint>
#include <optional>

#include "Core/DomainExport.h"
#include "Core/DomainIds.h"
#include "Core/Math.h"

namespace hyperion::domain {

enum class EnvironmentRegionKind : std::uint8_t {
  Starship,
  ColonyPlanet,
  Earth,
  EarthCoreElevator,
  OrbitalTransit,
};

enum class GravityFieldMode : std::uint8_t {
  Normal,
  Inverted,
  ZeroGravity,
  TransitioningToZeroG,
  TransitioningToGravity,
};

enum class GravityCause : std::uint8_t {
  PlanetaryDefault,
  StarshipGenerator,
  StarshipGeneratorOffline,
  PlanetaryZeroGTransit,
  EarthCoreElevatorTransit,
  AntiGravityVolume,
};

enum class GravityRegime : std::uint8_t {
  ZeroG,
  LowG,
  NormalG,
  HighG,
  InvertedG,
  AntiGravityField,
};

enum class SectorGravityMode : std::uint8_t {
  Nominal,
  ArtificialOffline,
  ArtificialInverted,
  CoreTransitZeroG,
};

enum class ElevatorTransitPhase : std::uint8_t {
  NotApplicable,
  SurfaceEntry,
  Descending,
  CoreZeroG,
  Ascending,
  SurfaceExit,
};

enum class GravityEventScope : std::uint8_t {
  Global,
  Sector,
};

enum class GravityEventKind : std::uint8_t {
  CelestialFlybyZeroG,
  EarthCoreTransitZeroG,
  ArtificialGravityOutage,
  ArtificialGravityInversion,
};

struct HYPERIONDOMAIN_API SectorGravityState {
  SectorId              sector_id            = kInvalidSectorId;
  EnvironmentRegionKind region               = EnvironmentRegionKind::Earth;
  SectorGravityMode     mode                 = SectorGravityMode::Nominal;
  ElevatorTransitPhase  transit_phase        = ElevatorTransitPhase::NotApplicable;
  MilliG                current_gravity_mg   = kEarthStandardGravityMg;
  Milliseconds          warning_remaining_ms = 0;
};

struct HYPERIONDOMAIN_API GravityEventState {
  GravityEventId    event_id            = kInvalidGravityEventId;
  GravityEventScope scope               = GravityEventScope::Global;
  SectorId          target_sector_id    = kInvalidSectorId;
  GravityEventKind  kind                = GravityEventKind::CelestialFlybyZeroG;
  MilliG            override_gravity_mg = kZeroGravityMg;
  Milliseconds      remaining_ms        = 0;
};

struct HYPERIONDOMAIN_API GlobalGravityState {
  EnvironmentRegionKind region = EnvironmentRegionKind::Earth;
  GravityFieldMode      mode   = GravityFieldMode::Normal;
  GravityCause          cause  = GravityCause::PlanetaryDefault;
  Vec3                  acceleration_cm_per_sec2{0.0f, 0.0f, -981.0f};
  MilliG                gravity_mg              = kEarthStandardGravityMg;
  ElevatorTransitPhase  transit_phase           = ElevatorTransitPhase::NotApplicable;
  Milliseconds          transition_remaining_ms = 0;
};

struct HYPERIONDOMAIN_API EffectiveGravity {
  Vec3                          acceleration_cm_per_sec2{0.0f, 0.0f, -981.0f};
  float                         magnitude_cm_per_sec2 = 981.0f;
  MilliG                        gravity_mg            = kEarthStandardGravityMg;
  GravityRegime                 regime                = GravityRegime::NormalG;
  GravityFieldMode              mode                  = GravityFieldMode::Normal;
  GravityCause                  primary_cause         = GravityCause::PlanetaryDefault;
  std::optional<VolumeId>       influencing_volume_id;
  std::optional<GravityEventId> dominant_event_id;
};

struct HYPERIONDOMAIN_API GravityQueryContext {
  EntityId entity_id = kInvalidEntityId;
  TeamId   team_id   = kInvalidTeamId;
  SectorId sector_id = kInvalidSectorId;
  Vec3     position_cm{};
};

} // namespace hyperion::domain
