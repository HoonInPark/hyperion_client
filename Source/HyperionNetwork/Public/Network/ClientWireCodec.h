#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

#include "Core/DomainIds.h"
#include "Network/NetworkClientConfig.h"
#include "Network/NetworkExport.h"
#include "Replication/PlayerCommand.h"
#include "Replication/WorldSnapshot.h"

namespace hyperion::network {

inline constexpr std::size_t kMaxWirePacketBytes = 65536;

class HYPERIONNETWORK_API ClientWireCodec final {
 public:
  static auto ExpectedProtocolVersion() -> std::string_view;
  static auto ExpectedSchemaSha256() -> std::string_view;

  static auto FrameTcpPacket(std::span<const std::uint8_t> payload) -> std::vector<std::uint8_t>;

  static auto TryExtractTcpFrame(std::vector<std::uint8_t>& recv_buf,
                                 std::vector<std::uint8_t>& out_payload) -> bool;

  static auto EncodeHandshakeRequest(std::string_view protocol_version,
                                     std::string_view schema_sha256,
                                     std::string_view client_name,
                                     std::uint16_t    client_udp_bind_number) -> std::vector<std::uint8_t>;

  static auto EncodeClientInput(const domain::PlayerCommand& command) -> std::vector<std::uint8_t>;

  static auto EncodeHeartbeatPing(domain::Milliseconds client_time_ms) -> std::vector<std::uint8_t>;

  static auto DecodeHandshakeResponse(std::span<const std::uint8_t> bytes) -> std::optional<HandshakeOutcome>;

  static auto DecodeWorldSnapshot(std::span<const std::uint8_t> bytes) -> std::optional<domain::WorldSnapshot>;

  static auto DecodeHeartbeatPong(std::span<const std::uint8_t> bytes) -> std::optional<std::pair<domain::Milliseconds,
                                                                                                  domain::Milliseconds>>;
};

} // namespace hyperion::network
