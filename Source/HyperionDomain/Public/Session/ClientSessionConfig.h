#pragma once

#include <cstddef>
#include <cstdint>

#include "AntiGravity/AntiGravityModel.h"
#include "Capture/CaptureModel.h"
#include "Core/DomainExport.h"
#include "Core/DomainIds.h"
#include "LaserSniper/LaserSniperModel.h"
#include "Session/MatchConfig.h"
#include "Thruster/ThrusterModel.h"

namespace hyperion::domain {

enum class SessionConnectionState : std::uint8_t {
  Disconnected,
  Connecting,
  Handshaking,
  InMatch,
  Reconnecting,
};

struct HYPERIONDOMAIN_API ClientSessionConfig {
  std::uint32_t         tick_rate_hz               = 60;
  std::uint32_t         snapshot_rate_hz           = 30;
  Milliseconds          interpolation_delay_ms     = 100;
  Milliseconds          max_render_clock_drift_ms  = 150;
  Milliseconds          pending_command_timeout_ms = 1500;
  std::size_t           snapshot_buffer_capacity   = 64;
  AntiGravityRuleConfig anti_gravity_rules{};
  ThrusterPolicyConfig  thruster_config{};
  CaptureRuleConfig     capture_rules{};
  LaserSniperRuleConfig laser_sniper_rules{};
  MatchConfig           match_config{};
};

} // namespace hyperion::domain
