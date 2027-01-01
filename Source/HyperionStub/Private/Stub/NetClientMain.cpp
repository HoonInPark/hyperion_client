#include <chrono>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "Network/HyperionSocketClient.h"
#include "Session/ClientDomainSession.h"
#include "Stub/StubLogSink.h"

namespace {

auto ParseUint16Arg(const char* text, std::uint16_t fallback) -> std::uint16_t {
  if (text == nullptr || text[0] == '\0') {
    return fallback;
  }
  char*               end = nullptr;
  const unsigned long val = std::strtoul(text, &end, 10);
  if (end == text || *end != '\0' || val > 65535UL) {
    return fallback;
  }
  return static_cast<std::uint16_t>(val);
}

} // namespace

auto main(int argc, char** argv) -> int {
  hyperion::network::NetworkClientConfig net_cfg{};
  std::string                            mode = "udp";

  for (int i = 1; i + 1 < argc; i += 2) {
    if (std::strcmp(argv[i], "--host") == 0) {
      net_cfg.server_host = argv[i + 1];
    } else if (std::strcmp(argv[i], "--tcp") == 0) {
      net_cfg.tcp_bind_number = ParseUint16Arg(argv[i + 1], net_cfg.tcp_bind_number);
    } else if (std::strcmp(argv[i], "--udp") == 0) {
      net_cfg.udp_bind_number = ParseUint16Arg(argv[i + 1], net_cfg.udp_bind_number);
    } else if (std::strcmp(argv[i], "--mode") == 0) {
      mode = argv[i + 1];
    } else if (std::strcmp(argv[i], "--name") == 0) {
      net_cfg.client_name = argv[i + 1];
    }
  }

  if (mode == "tcp") {
    net_cfg.use_udp_for_gameplay = false;
  } else if (mode == "udp") {
    net_cfg.use_udp_for_gameplay = true;
  } else if (mode == "bad-version") {
    net_cfg.use_udp_for_gameplay      = false;
    net_cfg.protocol_version_override = "0.0.1";
  } else if (mode == "bad-hash") {
    net_cfg.use_udp_for_gameplay   = false;
    net_cfg.schema_sha256_override = "deadbeef";
  } else {
    std::cerr << "Invalid --mode: " << mode << '\n';
    return 2;
  }

  auto socket_client = std::make_shared<hyperion::network::HyperionSocketClient>();
  auto sink          = std::make_shared<hyperion::stub::StubLogSink>(std::cout);

  const hyperion::network::HandshakeOutcome hs = socket_client->ConnectAndHandshake(net_cfg);
  if (mode == "bad-version") {
    std::cout << "[NET] bad-version handshake status=" << static_cast<int>(hs.status) << '\n';
    return (hs.status == hyperion::network::HandshakeStatus::ProtocolVersionMismatch) ? 0 : 1;
  }
  if (mode == "bad-hash") {
    std::cout << "[NET] bad-hash handshake status=" << static_cast<int>(hs.status) << '\n';
    return (hs.status == hyperion::network::HandshakeStatus::SchemaHashMismatch) ? 0 : 1;
  }

  if (hs.status != hyperion::network::HandshakeStatus::Accepted) {
    std::cerr << "[NET] Handshake failed, status=" << static_cast<int>(hs.status) << '\n';
    return 1;
  }

  std::cout << "[NET] Handshake ACCEPTED mode=" << mode
            << " actor_id=" << hs.assigned_actor_id
            << " team_id=" << hs.assigned_team_id
            << " sector_id=" << hs.initial_sector_id
            << " server_udp=" << hs.server_udp_bind_number
            << " version=" << hs.server_protocol_version
            << " tick_hz=" << hs.match_config.tick_rate_hz
            << " snapshot_hz=" << hs.match_config.snapshot_rate_hz
            << " max_fuel=" << hs.match_config.thruster_max_fuel_units
            << '\n';

  hyperion::domain::ClientDomainSession session(
      hs.assigned_actor_id,
      hyperion::domain::ClientSessionConfig{},
      socket_client,
      sink);
  session.ApplyMatchConfig(hs.match_config);
  session.SetConnectionState(hyperion::domain::SessionConnectionState::InMatch);

  std::vector<hyperion::domain::WorldSnapshot> snapshots;
  std::size_t                                  accepted_snapshots  = 0;
  hyperion::domain::Milliseconds               last_server_time_ms = 0;
  bool                                         sent_grenade        = false;
  bool                                         sent_fire           = false;
  bool                                         saw_grenade_ack     = false;
  bool                                         saw_fire_ack        = false;

  const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(1500);
  while (std::chrono::steady_clock::now() < deadline && socket_client->IsConnected()) {
    snapshots.clear();
    socket_client->PollSnapshots(snapshots);
    for (const hyperion::domain::WorldSnapshot& snap : snapshots) {
      const auto ingest = session.IngestServerSnapshot(snap);
      if (ingest == hyperion::domain::SnapshotIngestResult::Accepted) {
        ++accepted_snapshots;
        last_server_time_ms = snap.server_time_ms;
        if (accepted_snapshots <= 3 || !snap.command_acks.empty()) {
          sink->LogSnapshotIngested(snap, ingest);
        }
        for (const hyperion::domain::CommandAck& ack : snap.command_acks) {
          if (ack.rejection_reason == hyperion::domain::CommandRejectionReason::None) {
            if (ack.action_kind == hyperion::domain::DiscreteActionKind::ThrowAntiGravityGrenade) {
              saw_grenade_ack = true;
            } else if (ack.action_kind == hyperion::domain::DiscreteActionKind::FireWeapon) {
              saw_fire_ack = true;
            }
          }
        }
      }
    }

    if (accepted_snapshots >= 1 && !sent_grenade) {
      hyperion::domain::RawPlayerInput grenade_input{};
      grenade_input.aim_origin_cm                      = hyperion::domain::Vec3{100.0f, 0.0f, 120.0f};
      grenade_input.aim_direction                      = hyperion::domain::Vec3{1.0f, 0.0f, 0.2f};
      grenade_input.throw_anti_gravity_grenade_pressed = true;
      const auto res                                   = session.SubmitPlayerInput(grenade_input, last_server_time_ms);
      sink->LogCommandSubmission(res);
      sent_grenade = (res.status == hyperion::domain::CommandDispatchStatus::Sent);
    } else if (accepted_snapshots >= 2 && !sent_fire) {
      hyperion::domain::RawPlayerInput fire_input{};
      fire_input.aim_origin_cm = hyperion::domain::Vec3{100.0f, 0.0f, 120.0f};
      fire_input.aim_direction = hyperion::domain::Vec3{1.0f, 0.0f, 0.0f};
      fire_input.fire_pressed  = true;
      const auto res           = session.SubmitPlayerInput(fire_input, last_server_time_ms);
      sink->LogCommandSubmission(res);
      sent_fire = (res.status == hyperion::domain::CommandDispatchStatus::Sent);
    }

    if (sent_grenade && sent_fire && saw_grenade_ack && saw_fire_ack && accepted_snapshots >= 5) {
      break;
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }

  const auto view = session.BuildRenderView();
  if (view.has_value()) {
    sink->LogRenderView(view.value());
  }

  socket_client->Disconnect();
  session.SetConnectionState(hyperion::domain::SessionConnectionState::Disconnected);

  std::cout << "[NET] Summary mode=" << mode
            << " accepted_snapshots=" << accepted_snapshots
            << " sent_grenade=" << sent_grenade
            << " sent_fire=" << sent_fire
            << " saw_grenade_ack=" << saw_grenade_ack
            << " saw_fire_ack=" << saw_fire_ack
            << " events=" << sink->GetEventCount()
            << '\n';

  return (accepted_snapshots >= 1 && sent_grenade && sent_fire && saw_grenade_ack && saw_fire_ack) ? 0 : 1;
}
