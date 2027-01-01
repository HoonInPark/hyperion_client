#pragma once

#include <cstdint>

namespace hyperion::domain {

using EntityId = std::uint64_t;
using TeamId = std::uint32_t;
using VolumeId = std::uint64_t;
using ServerTick = std::uint64_t;
using InputSequence = std::uint64_t;
using Milliseconds = std::int64_t;

inline constexpr EntityId kInvalidEntityId = 0;
inline constexpr TeamId kInvalidTeamId = 0;
inline constexpr VolumeId kInvalidVolumeId = 0;
inline constexpr ServerTick kInvalidServerTick = 0;
inline constexpr InputSequence kInvalidInputSequence = 0;

}
