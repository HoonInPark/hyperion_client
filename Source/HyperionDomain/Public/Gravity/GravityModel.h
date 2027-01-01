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

struct HYPERIONDOMAIN_API GlobalGravityState {
  EnvironmentRegionKind region = EnvironmentRegionKind::Earth;
  GravityFieldMode mode = GravityFieldMode::Normal;
  GravityCause cause = GravityCause::PlanetaryDefault;
  Vec3 acceleration{0.0f, 0.0f, -9.81f};
  Milliseconds transition_remaining_ms = 0;
};

struct HYPERIONDOMAIN_API EffectiveGravity {
  Vec3 acceleration{0.0f, 0.0f, -9.81f};
  float magnitude = 9.81f;
  GravityFieldMode mode = GravityFieldMode::Normal;
  GravityCause primary_cause = GravityCause::PlanetaryDefault;
  std::optional<VolumeId> influencing_volume_id;
};

struct HYPERIONDOMAIN_API GravityQueryContext {
  EntityId entity_id = kInvalidEntityId;
  TeamId team_id = kInvalidTeamId;
  Vec3 position{};
};

}
