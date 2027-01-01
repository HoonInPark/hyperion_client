#pragma once

#include <cstdint>

namespace hyperion::domain {

using EntityId       = std::uint64_t;
using TeamId         = std::uint32_t;
using SectorId       = std::uint64_t;
using GrenadeId      = std::uint64_t;
using WeaponId       = std::uint64_t;
using VolumeId       = std::uint64_t;
using GravityEventId = std::uint64_t;
using ServerTick     = std::uint64_t;
using InputSequence  = std::uint64_t;
using Milliseconds   = std::int64_t;
using MilliG         = std::int32_t;

inline constexpr EntityId       kInvalidEntityId       = 0;
inline constexpr TeamId         kInvalidTeamId         = 0;
inline constexpr SectorId       kInvalidSectorId       = 0;
inline constexpr GrenadeId      kInvalidGrenadeId      = 0;
inline constexpr WeaponId       kInvalidWeaponId       = 0;
inline constexpr VolumeId       kInvalidVolumeId       = 0;
inline constexpr GravityEventId kInvalidGravityEventId = 0;
inline constexpr ServerTick     kInvalidServerTick     = 0;
inline constexpr InputSequence  kInvalidInputSequence  = 0;

inline constexpr MilliG kZeroGravityMg          = 0;
inline constexpr MilliG kEarthStandardGravityMg = 1000;
inline constexpr MilliG kDefaultColonyGravityMg = 380;
inline constexpr MilliG kDefaultAntiGravityMg   = -600;
inline constexpr float  kGravityCmPerSec2PerMg  = 0.981f;

} // namespace hyperion::domain
