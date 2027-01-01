#pragma once

#include <cstddef>

#include "AntiGravity/AntiGravityModel.h"
#include "Core/DomainExport.h"
#include "Core/DomainIds.h"
#include "Thruster/ThrusterModel.h"

namespace hyperion::domain {

struct HYPERIONDOMAIN_API ClientSessionConfig {
  Milliseconds interpolation_delay_ms = 100;
  Milliseconds max_render_clock_drift_ms = 150;
  Milliseconds pending_command_timeout_ms = 1500;
  std::size_t snapshot_buffer_capacity = 64;
  AntiGravityRuleConfig anti_gravity_rules{};
  ThrusterPolicyConfig thruster_config{};
};

}
