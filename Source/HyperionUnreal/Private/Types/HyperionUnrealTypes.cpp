#include "Types/HyperionUnrealTypes.h"

FVector FHyperionTypeAdapter::ToUeVector(const hyperion::domain::Vec3& Value) { return FVector(static_cast<double>(Value.x), static_cast<double>(Value.y), static_cast<double>(Value.z)); }

hyperion::domain::Vec3 FHyperionTypeAdapter::FromUeVector(const FVector& Value) {
  return hyperion::domain::Vec3{static_cast<float>(Value.X), static_cast<float>(Value.Y), static_cast<float>(Value.Z)};
}

FQuat FHyperionTypeAdapter::ToUeQuat(const hyperion::domain::Quat& Value) {
  FQuat Result(static_cast<double>(Value.x), static_cast<double>(Value.y), static_cast<double>(Value.z), static_cast<double>(Value.w));
  Result.Normalize();
  return Result;
}

hyperion::domain::Quat FHyperionTypeAdapter::FromUeQuat(const FQuat& Value) {
  FQuat Normalized = Value;
  Normalized.Normalize();
  return hyperion::domain::Quat{static_cast<float>(Normalized.X), static_cast<float>(Normalized.Y), static_cast<float>(Normalized.Z), static_cast<float>(Normalized.W)};
}

FRotator FHyperionTypeAdapter::ToUeRotator(const hyperion::domain::LookAngles& Value) {
  return FRotator(static_cast<double>(Value.pitch_deg), static_cast<double>(Value.yaw_deg), static_cast<double>(Value.roll_deg));
}

hyperion::domain::LookAngles FHyperionTypeAdapter::FromUeRotator(const FRotator& Value) {
  return hyperion::domain::LookAngles{static_cast<float>(Value.Yaw), static_cast<float>(Value.Pitch), static_cast<float>(Value.Roll)};
}

FVector FHyperionTypeAdapter::ToUeGravityDirection(const hyperion::domain::EffectiveGravity& Gravity) {
  const FVector Accel = ToUeVector(Gravity.acceleration_cm_per_sec2);
  if (Accel.SizeSquared() <= 1.0e-6) {
    return FVector::ZeroVector;
  }
  return Accel.GetSafeNormal();
}

float FHyperionTypeAdapter::ToUeGravityScale(const hyperion::domain::EffectiveGravity& Gravity) {
  return static_cast<float>(Gravity.gravity_mg) / static_cast<float>(hyperion::domain::kEarthStandardGravityMg);
}

EHyperionControlMode FHyperionTypeAdapter::ToControlMode(hyperion::domain::ControlMode Mode) {
  switch (Mode) {
    case hyperion::domain::ControlMode::Grounded:
      return EHyperionControlMode::Grounded;
    case hyperion::domain::ControlMode::ZeroGThruster:
      return EHyperionControlMode::ZeroGThruster;
    case hyperion::domain::ControlMode::AntiGravitySuspended:
      return EHyperionControlMode::AntiGravitySuspended;
  }
  return EHyperionControlMode::Grounded;
}

EHyperionGravityFieldMode FHyperionTypeAdapter::ToGravityFieldMode(hyperion::domain::GravityFieldMode Mode) {
  switch (Mode) {
    case hyperion::domain::GravityFieldMode::Normal:
      return EHyperionGravityFieldMode::Normal;
    case hyperion::domain::GravityFieldMode::Inverted:
      return EHyperionGravityFieldMode::Inverted;
    case hyperion::domain::GravityFieldMode::ZeroGravity:
      return EHyperionGravityFieldMode::ZeroGravity;
    case hyperion::domain::GravityFieldMode::TransitioningToZeroG:
      return EHyperionGravityFieldMode::TransitioningToZeroG;
    case hyperion::domain::GravityFieldMode::TransitioningToGravity:
      return EHyperionGravityFieldMode::TransitioningToGravity;
  }
  return EHyperionGravityFieldMode::Normal;
}

EHyperionGravityRegime FHyperionTypeAdapter::ToGravityRegime(hyperion::domain::GravityRegime Regime) {
  switch (Regime) {
    case hyperion::domain::GravityRegime::ZeroG:
      return EHyperionGravityRegime::ZeroG;
    case hyperion::domain::GravityRegime::LowG:
      return EHyperionGravityRegime::LowG;
    case hyperion::domain::GravityRegime::NormalG:
      return EHyperionGravityRegime::NormalG;
    case hyperion::domain::GravityRegime::HighG:
      return EHyperionGravityRegime::HighG;
    case hyperion::domain::GravityRegime::InvertedG:
      return EHyperionGravityRegime::InvertedG;
    case hyperion::domain::GravityRegime::AntiGravityField:
      return EHyperionGravityRegime::AntiGravityField;
  }
  return EHyperionGravityRegime::NormalG;
}

EHyperionEnvironmentRegion FHyperionTypeAdapter::ToEnvironmentRegion(hyperion::domain::EnvironmentRegionKind Region) {
  switch (Region) {
    case hyperion::domain::EnvironmentRegionKind::Starship:
      return EHyperionEnvironmentRegion::Starship;
    case hyperion::domain::EnvironmentRegionKind::ColonyPlanet:
      return EHyperionEnvironmentRegion::ColonyPlanet;
    case hyperion::domain::EnvironmentRegionKind::Earth:
      return EHyperionEnvironmentRegion::Earth;
    case hyperion::domain::EnvironmentRegionKind::EarthCoreElevator:
      return EHyperionEnvironmentRegion::EarthCoreElevator;
    case hyperion::domain::EnvironmentRegionKind::OrbitalTransit:
      return EHyperionEnvironmentRegion::OrbitalTransit;
  }
  return EHyperionEnvironmentRegion::Earth;
}

EHyperionElevatorPhase FHyperionTypeAdapter::ToElevatorPhase(hyperion::domain::ElevatorTransitPhase Phase) {
  switch (Phase) {
    case hyperion::domain::ElevatorTransitPhase::NotApplicable:
      return EHyperionElevatorPhase::NotApplicable;
    case hyperion::domain::ElevatorTransitPhase::SurfaceEntry:
      return EHyperionElevatorPhase::SurfaceEntry;
    case hyperion::domain::ElevatorTransitPhase::Descending:
      return EHyperionElevatorPhase::Descending;
    case hyperion::domain::ElevatorTransitPhase::CoreZeroG:
      return EHyperionElevatorPhase::CoreZeroG;
    case hyperion::domain::ElevatorTransitPhase::Ascending:
      return EHyperionElevatorPhase::Ascending;
    case hyperion::domain::ElevatorTransitPhase::SurfaceExit:
      return EHyperionElevatorPhase::SurfaceExit;
  }
  return EHyperionElevatorPhase::NotApplicable;
}

EHyperionFaction FHyperionTypeAdapter::ToFaction(hyperion::domain::FactionKind Faction) {
  switch (Faction) {
    case hyperion::domain::FactionKind::Coalition:
      return EHyperionFaction::Coalition;
    case hyperion::domain::FactionKind::Rebel:
      return EHyperionFaction::Rebel;
  }
  return EHyperionFaction::Coalition;
}

EHyperionCombatantRole FHyperionTypeAdapter::ToCombatantRole(hyperion::domain::CombatantRole Role) {
  switch (Role) {
    case hyperion::domain::CombatantRole::StandardInfantry:
      return EHyperionCombatantRole::StandardInfantry;
    case hyperion::domain::CombatantRole::Hacker:
      return EHyperionCombatantRole::Hacker;
    case hyperion::domain::CombatantRole::CoalitionSniper:
      return EHyperionCombatantRole::CoalitionSniper;
  }
  return EHyperionCombatantRole::StandardInfantry;
}

EHyperionLifecycle FHyperionTypeAdapter::ToLifecycle(hyperion::domain::CombatantLifecycle Lifecycle) {
  switch (Lifecycle) {
    case hyperion::domain::CombatantLifecycle::Alive:
      return EHyperionLifecycle::Alive;
    case hyperion::domain::CombatantLifecycle::Eliminated:
      return EHyperionLifecycle::Eliminated;
    case hyperion::domain::CombatantLifecycle::DownedDbno:
      return EHyperionLifecycle::DownedDbno;
    case hyperion::domain::CombatantLifecycle::Captured:
      return EHyperionLifecycle::Captured;
  }
  return EHyperionLifecycle::Alive;
}

EHyperionCoverState FHyperionTypeAdapter::ToCoverState(hyperion::domain::CoverState Cover) {
  switch (Cover) {
    case hyperion::domain::CoverState::Exposed:
      return EHyperionCoverState::Exposed;
    case hyperion::domain::CoverState::InCover:
      return EHyperionCoverState::InCover;
    case hyperion::domain::CoverState::FlushedByAntiGravity:
      return EHyperionCoverState::FlushedByAntiGravity;
  }
  return EHyperionCoverState::Exposed;
}

EHyperionThrusterAlert FHyperionTypeAdapter::ToThrusterAlert(hyperion::domain::ThrusterHudAlert Alert) {
  switch (Alert) {
    case hyperion::domain::ThrusterHudAlert::Nominal:
      return EHyperionThrusterAlert::Nominal;
    case hyperion::domain::ThrusterHudAlert::LowFuel:
      return EHyperionThrusterAlert::LowFuel;
    case hyperion::domain::ThrusterHudAlert::DepletedCartridgeAvailable:
      return EHyperionThrusterAlert::DepletedCartridgeAvailable;
    case hyperion::domain::ThrusterHudAlert::DepletedNoCartridges:
      return EHyperionThrusterAlert::DepletedNoCartridges;
    case hyperion::domain::ThrusterHudAlert::Reloading:
      return EHyperionThrusterAlert::Reloading;
  }
  return EHyperionThrusterAlert::Nominal;
}

EHyperionLaserChargeTier FHyperionTypeAdapter::ToLaserChargeTier(hyperion::domain::LaserChargeTier Tier) {
  switch (Tier) {
    case hyperion::domain::LaserChargeTier::Idle:
      return EHyperionLaserChargeTier::Idle;
    case hyperion::domain::LaserChargeTier::Tap:
      return EHyperionLaserChargeTier::Tap;
    case hyperion::domain::LaserChargeTier::Mid:
      return EHyperionLaserChargeTier::Mid;
    case hyperion::domain::LaserChargeTier::Full:
      return EHyperionLaserChargeTier::Full;
  }
  return EHyperionLaserChargeTier::Idle;
}

EHyperionOpticalShroudState FHyperionTypeAdapter::ToOpticalShroudState(hyperion::domain::OpticalShroudState State) {
  switch (State) {
    case hyperion::domain::OpticalShroudState::Uncovered:
      return EHyperionOpticalShroudState::Uncovered;
    case hyperion::domain::OpticalShroudState::Covered:
      return EHyperionOpticalShroudState::Covered;
    case hyperion::domain::OpticalShroudState::ForcedAutoVent:
      return EHyperionOpticalShroudState::ForcedAutoVent;
  }
  return EHyperionOpticalShroudState::Uncovered;
}

EHyperionSuitGlowLevel FHyperionTypeAdapter::ToSuitGlowLevel(hyperion::domain::SuitGlowLevel Level) {
  switch (Level) {
    case hyperion::domain::SuitGlowLevel::Dark:
      return EHyperionSuitGlowLevel::Dark;
    case hyperion::domain::SuitGlowLevel::DimConduit:
      return EHyperionSuitGlowLevel::DimConduit;
    case hyperion::domain::SuitGlowLevel::BrightCore:
      return EHyperionSuitGlowLevel::BrightCore;
    case hyperion::domain::SuitGlowLevel::BlindingFullSuit:
      return EHyperionSuitGlowLevel::BlindingFullSuit;
    case hyperion::domain::SuitGlowLevel::ShroudSuppressed:
      return EHyperionSuitGlowLevel::ShroudSuppressed;
  }
  return EHyperionSuitGlowLevel::Dark;
}

EHyperionThermalBand FHyperionTypeAdapter::ToThermalBand(hyperion::domain::ThermalDetectionBand Band) {
  switch (Band) {
    case hyperion::domain::ThermalDetectionBand::Undetected:
      return EHyperionThermalBand::Undetected;
    case hyperion::domain::ThermalDetectionBand::ClearSilhouette:
      return EHyperionThermalBand::ClearSilhouette;
    case hyperion::domain::ThermalDetectionBand::BrightBeacon:
      return EHyperionThermalBand::BrightBeacon;
    case hyperion::domain::ThermalDetectionBand::FaintResidual:
      return EHyperionThermalBand::FaintResidual;
  }
  return EHyperionThermalBand::Undetected;
}

EHyperionConnectionState FHyperionTypeAdapter::ToConnectionState(hyperion::domain::SessionConnectionState State) {
  switch (State) {
    case hyperion::domain::SessionConnectionState::Disconnected:
      return EHyperionConnectionState::Disconnected;
    case hyperion::domain::SessionConnectionState::Connecting:
      return EHyperionConnectionState::Connecting;
    case hyperion::domain::SessionConnectionState::Handshaking:
      return EHyperionConnectionState::Handshaking;
    case hyperion::domain::SessionConnectionState::InMatch:
      return EHyperionConnectionState::InMatch;
    case hyperion::domain::SessionConnectionState::Reconnecting:
      return EHyperionConnectionState::Reconnecting;
  }
  return EHyperionConnectionState::Disconnected;
}

EHyperionExtractionStage FHyperionTypeAdapter::ToExtractionStage(hyperion::domain::BiometricExtractionStage Stage) {
  switch (Stage) {
    case hyperion::domain::BiometricExtractionStage::Idle:
      return EHyperionExtractionStage::Idle;
    case hyperion::domain::BiometricExtractionStage::PulseSync:
      return EHyperionExtractionStage::PulseSync;
    case hyperion::domain::BiometricExtractionStage::IrisScan:
      return EHyperionExtractionStage::IrisScan;
    case hyperion::domain::BiometricExtractionStage::NeuralClone:
      return EHyperionExtractionStage::NeuralClone;
    case hyperion::domain::BiometricExtractionStage::Completed:
      return EHyperionExtractionStage::Completed;
    case hyperion::domain::BiometricExtractionStage::AbortedBricked:
      return EHyperionExtractionStage::AbortedBricked;
  }
  return EHyperionExtractionStage::Idle;
}

FHyperionCombatantViewState FHyperionTypeAdapter::ToCombatantViewState(const hyperion::domain::PlayerRenderView& Player,
                                                                       hyperion::domain::EntityId                LocalPlayerId) {
  FHyperionCombatantViewState Out;
  Out.EntityId                = static_cast<int64>(Player.entity_id);
  Out.TeamId                  = static_cast<int32>(Player.team_id);
  Out.SectorId                = static_cast<int64>(Player.sector_id);
  Out.PositionCm              = ToUeVector(Player.pose.position_cm);
  Out.VelocityCmPerSec        = ToUeVector(Player.pose.velocity_cm_per_sec);
  Out.Orientation             = ToUeQuat(Player.pose.orientation);
  Out.Health                  = Player.health;
  Out.MaxHealth               = Player.max_health;
  Out.Shield                  = Player.shield;
  Out.MaxShield               = Player.max_shield;
  Out.Faction                 = ToFaction(Player.faction);
  Out.Role                    = ToCombatantRole(Player.role);
  Out.Lifecycle               = ToLifecycle(Player.lifecycle);
  Out.GravityMilliG           = Player.effective_gravity.gravity_mg;
  Out.GravityDirection        = ToUeGravityDirection(Player.effective_gravity);
  Out.GravityFieldMode        = ToGravityFieldMode(Player.effective_gravity.mode);
  Out.GravityRegime           = ToGravityRegime(Player.effective_gravity.regime);
  Out.ControlMode             = ToControlMode(Player.control_mode);
  Out.CoverState              = ToCoverState(Player.cover_state);
  Out.ThrusterFuelUnits       = Player.thruster.continuous_fuel_units;
  Out.MaxThrusterFuelUnits    = Player.thruster.max_fuel_units;
  Out.ReserveCartridges       = Player.thruster.reserve_cartridges;
  Out.ThrusterAlert           = ToThrusterAlert(Player.thruster_alert);
  Out.RemainingGrenades       = Player.grenade_inventory.remaining_grenades;
  Out.GrenadeCooldownMs       = static_cast<int32>(Player.grenade_inventory.cooldown_remaining_ms);
  Out.CaptureProgressPermille = Player.capture_status.extraction_progress_permille;
  Out.RescueProgressPermille  = Player.capture_status.rescue_progress_permille;
  Out.ExtractionStage         = ToExtractionStage(Player.capture_status.extraction_stage);
  Out.SuitBatteryPermille     = Player.suit_laser.suit_battery_permille;
  Out.ThermalLoadPermille     = Player.suit_laser.thermal_load_permille;
  Out.LaserChargeTier         = ToLaserChargeTier(Player.suit_laser.charge_tier);
  Out.OpticalShroudState      = ToOpticalShroudState(Player.suit_laser.shroud_state);
  Out.SuitGlowLevel           = ToSuitGlowLevel(Player.suit_glow_level);
  Out.ThermalBand             = ToThermalBand(Player.thermal_detection_by_local_observer);
  Out.bIsLocalPlayer          = (LocalPlayerId != hyperion::domain::kInvalidEntityId) && (Player.entity_id == LocalPlayerId);
  return Out;
}

FHyperionAntiGravityFieldView FHyperionTypeAdapter::ToFieldView(const hyperion::domain::AntiGravityVolumeState& Volume) {
  FHyperionAntiGravityFieldView Out;
  Out.VolumeId            = static_cast<int64>(Volume.volume_id);
  Out.OwnerEntityId       = static_cast<int64>(Volume.owner_entity_id);
  Out.CenterCm            = ToUeVector(Volume.center_cm);
  Out.RadiusCm            = static_cast<float>(Volume.radius_cm);
  Out.LiftDirection       = ToUeVector(Volume.lift_direction).GetSafeNormal();
  Out.LiftGravityMilliG   = Volume.lift_gravity_mg;
  Out.RemainingDurationMs = static_cast<int32>(Volume.remaining_duration_ms);
  return Out;
}

FHyperionWorldHudState FHyperionTypeAdapter::ToWorldHudState(const hyperion::domain::WorldRenderView& RenderView,
                                                             hyperion::domain::SessionConnectionState ConnectionState,
                                                             hyperion::domain::ServerTick             AuthoritativeTick,
                                                             hyperion::domain::EntityId               LocalPlayerId) {
  FHyperionWorldHudState Out;
  Out.ConnectionState          = ToConnectionState(ConnectionState);
  Out.AuthoritativeTick        = static_cast<int64>(AuthoritativeTick);
  Out.EnvironmentRegion        = ToEnvironmentRegion(RenderView.global_gravity.region);
  Out.GravityFieldMode         = ToGravityFieldMode(RenderView.global_gravity.mode);
  Out.ElevatorPhase            = ToElevatorPhase(RenderView.global_gravity.transit_phase);
  Out.GlobalGravityMilliG      = RenderView.global_gravity.gravity_mg;
  Out.TransitionWarningMs      = static_cast<int32>(RenderView.global_gravity.transition_remaining_ms);
  Out.RebelAdvancePermille     = RenderView.match_objective.rebel_advance_progress_permille;
  Out.CoalitionAssetsExtracted = static_cast<int32>(RenderView.match_objective.coalition_assets_extracted);
  Out.CoalitionAssetsBricked   = static_cast<int32>(RenderView.match_objective.coalition_assets_bricked);
  Out.CoalitionDenialKills     = static_cast<int32>(RenderView.match_objective.coalition_denial_kills);
  Out.CoalitionRescues         = static_cast<int32>(RenderView.match_objective.coalition_rescues);
  Out.PlayerCount              = static_cast<int32>(RenderView.players.size());
  Out.ActiveFieldCount         = static_cast<int32>(RenderView.anti_gravity_volumes.size());
  Out.InFlightGrenadeCount     = static_cast<int32>(RenderView.in_flight_grenades.size());
  Out.bHasLocalPlayer          = RenderView.local_player.has_value();
  if (RenderView.local_player.has_value()) {
    Out.LocalPlayer = ToCombatantViewState(*RenderView.local_player, LocalPlayerId);
  }
  return Out;
}
