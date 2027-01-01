#pragma once

#include <cstdint>
#include <string>

#include "Core/DomainIds.h"
#include "Network/NetworkExport.h"
#include "Session/MatchConfig.h"

namespace hyperion::network {

enum class HandshakeStatus : std::uint8_t {
  Accepted,
  SocketInitFailed,
  SocketConnectFailed,
  SendFailed,
  RecvFailed,
  MalformedResponse,
  ProtocolVersionMismatch,
  SchemaHashMismatch,
  ServerFull,
  MalformedRequest,
  UnknownRejected,
};

struct HYPERIONNETWORK_API NetworkClientConfig {
  std::string          server_host     = "127.0.0.1";
  std::uint16_t        tcp_bind_number = 7777;
  std::uint16_t        udp_bind_number = 7778;
  std::string          client_name     = "hyperion_client";
  std::string          protocol_version_override{};
  std::string          schema_sha256_override{};
  bool                 use_udp_for_gameplay = true;
  domain::Milliseconds socket_timeout_ms    = 2000;
};

struct HYPERIONNETWORK_API HandshakeOutcome {
  HandshakeStatus     status                 = HandshakeStatus::SocketConnectFailed;
  domain::EntityId    assigned_actor_id      = domain::kInvalidEntityId;
  domain::TeamId      assigned_team_id       = domain::kInvalidTeamId;
  domain::SectorId    initial_sector_id      = domain::kInvalidSectorId;
  std::uint16_t       server_udp_bind_number = 0;
  domain::MatchConfig match_config{};
  std::string         server_protocol_version{};
  std::string         server_schema_sha256{};
};

} // namespace hyperion::network
