#include "Network/HyperionSocketClient.h"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#endif

#include <algorithm>
#include <cstdint>
#include <span>
#include <string>

#include "Network/ClientWireCodec.h"

namespace hyperion::network {

#ifdef _WIN32
namespace {

inline constexpr SOCKET kInvalidSock = INVALID_SOCKET;

auto CloseSock(SOCKET& sock) -> void {
  if (sock != kInvalidSock) {
    closesocket(sock);
    sock = kInvalidSock;
  }
}

auto SetNonBlocking(SOCKET sock) -> bool {
  u_long non_blocking = 1;
  return ioctlsocket(sock, FIONBIO, &non_blocking) == 0;
}

auto QueryBoundUdpNumber(SOCKET sock) -> std::uint16_t {
  sockaddr_in addr{};
  int         len = static_cast<int>(sizeof(addr));
  if (getsockname(sock, reinterpret_cast<sockaddr*>(&addr), &len) != 0) {
    return 0;
  }
  return ntohs(addr.sin_port);
}

auto SendAllTcp(SOCKET sock, std::span<const std::uint8_t> data) -> bool {
  std::size_t sent_total = 0;
  while (sent_total < data.size()) {
    const int chunk = static_cast<int>(std::min<std::size_t>(data.size() - sent_total, 65536));
    const int sent  = send(
        sock,
        reinterpret_cast<const char*>(data.data() + sent_total),
        chunk,
        0);
    if (sent <= 0) {
      return false;
    }
    sent_total += static_cast<std::size_t>(sent);
  }
  return true;
}

auto RecvExactTcp(SOCKET sock, std::uint8_t* dst, std::size_t count) -> bool {
  std::size_t total = 0;
  while (total < count) {
    const int received = recv(
        sock,
        reinterpret_cast<char*>(dst + total),
        static_cast<int>(count - total),
        0);
    if (received <= 0) {
      return false;
    }
    total += static_cast<std::size_t>(received);
  }
  return true;
}

auto RecvFramedTcpBlocking(SOCKET sock) -> std::vector<std::uint8_t> {
  std::uint8_t header[4]{};
  if (!RecvExactTcp(sock, header, 4)) {
    return {};
  }
  const std::uint32_t len = static_cast<std::uint32_t>(header[0]) |
                            (static_cast<std::uint32_t>(header[1]) << 8) |
                            (static_cast<std::uint32_t>(header[2]) << 16) |
                            (static_cast<std::uint32_t>(header[3]) << 24);
  if (len == 0 || len > kMaxWirePacketBytes) {
    return {};
  }
  std::vector<std::uint8_t> body(len);
  if (!RecvExactTcp(sock, body.data(), len)) {
    return {};
  }
  return body;
}

} // namespace
#endif

struct HyperionSocketClientImpl {
#ifdef _WIN32
  bool                      wsa_started = false;
  bool                      connected   = false;
  bool                      use_udp     = false;
  SOCKET                    tcp_socket  = kInvalidSock;
  SOCKET                    udp_socket  = kInvalidSock;
  sockaddr_in               server_udp_addr{};
  std::vector<std::uint8_t> tcp_recv_buf;
#endif

  ~HyperionSocketClientImpl() {
    Disconnect();
  }

  auto Disconnect() -> void {
#ifdef _WIN32
    CloseSock(tcp_socket);
    CloseSock(udp_socket);
    tcp_recv_buf.clear();
    connected = false;
    use_udp   = false;
    if (wsa_started) {
      WSACleanup();
      wsa_started = false;
    }
#endif
  }

  auto ConnectAndHandshake(const NetworkClientConfig& config) -> HandshakeOutcome {
    Disconnect();
    HandshakeOutcome outcome{};
#ifdef _WIN32
    WSADATA wsa_data{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
      outcome.status = HandshakeStatus::SocketInitFailed;
      return outcome;
    }
    wsa_started = true;

    std::uint16_t local_udp_num = 0;
    if (config.use_udp_for_gameplay) {
      udp_socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
      if (udp_socket == kInvalidSock) {
        Disconnect();
        outcome.status = HandshakeStatus::SocketInitFailed;
        return outcome;
      }
      sockaddr_in local_udp_addr{};
      local_udp_addr.sin_family = AF_INET;
      inet_pton(AF_INET, "127.0.0.1", &local_udp_addr.sin_addr);
      local_udp_addr.sin_port = 0;
      if (bind(udp_socket, reinterpret_cast<const sockaddr*>(&local_udp_addr), sizeof(local_udp_addr)) != 0) {
        Disconnect();
        outcome.status = HandshakeStatus::SocketInitFailed;
        return outcome;
      }
      local_udp_num = QueryBoundUdpNumber(udp_socket);
    }

    tcp_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (tcp_socket == kInvalidSock) {
      Disconnect();
      outcome.status = HandshakeStatus::SocketInitFailed;
      return outcome;
    }

    const DWORD timeout_ms = static_cast<DWORD>(config.socket_timeout_ms > 0 ? config.socket_timeout_ms : 2000);
    setsockopt(
        tcp_socket,
        SOL_SOCKET,
        SO_RCVTIMEO,
        reinterpret_cast<const char*>(&timeout_ms),
        static_cast<int>(sizeof(timeout_ms)));
    setsockopt(
        tcp_socket,
        SOL_SOCKET,
        SO_SNDTIMEO,
        reinterpret_cast<const char*>(&timeout_ms),
        static_cast<int>(sizeof(timeout_ms)));

    sockaddr_in server_tcp_addr{};
    server_tcp_addr.sin_family = AF_INET;
    server_tcp_addr.sin_port   = htons(config.tcp_bind_number);
    if (inet_pton(AF_INET, config.server_host.c_str(), &server_tcp_addr.sin_addr) != 1) {
      Disconnect();
      outcome.status = HandshakeStatus::SocketConnectFailed;
      return outcome;
    }

    if (connect(tcp_socket, reinterpret_cast<const sockaddr*>(&server_tcp_addr), sizeof(server_tcp_addr)) != 0) {
      Disconnect();
      outcome.status = HandshakeStatus::SocketConnectFailed;
      return outcome;
    }

    const std::string_view          version    = config.protocol_version_override.empty()
                                                     ? ClientWireCodec::ExpectedProtocolVersion()
                                                     : std::string_view(config.protocol_version_override);
    const std::string_view          schema_sha = config.schema_sha256_override.empty()
                                                     ? ClientWireCodec::ExpectedSchemaSha256()
                                                     : std::string_view(config.schema_sha256_override);
    const std::vector<std::uint8_t> req_bytes =
        ClientWireCodec::EncodeHandshakeRequest(version, schema_sha, config.client_name, local_udp_num);
    const std::vector<std::uint8_t> framed_req = ClientWireCodec::FrameTcpPacket(req_bytes);
    if (!SendAllTcp(tcp_socket, framed_req)) {
      Disconnect();
      outcome.status = HandshakeStatus::SendFailed;
      return outcome;
    }

    const std::vector<std::uint8_t> resp_bytes = RecvFramedTcpBlocking(tcp_socket);
    if (resp_bytes.empty()) {
      Disconnect();
      outcome.status = HandshakeStatus::RecvFailed;
      return outcome;
    }

    const std::optional<HandshakeOutcome> decoded = ClientWireCodec::DecodeHandshakeResponse(resp_bytes);
    if (!decoded.has_value()) {
      Disconnect();
      outcome.status = HandshakeStatus::MalformedResponse;
      return outcome;
    }

    outcome = decoded.value();
    if (outcome.status != HandshakeStatus::Accepted) {
      Disconnect();
      return outcome;
    }

    if (!SetNonBlocking(tcp_socket)) {
      Disconnect();
      outcome.status = HandshakeStatus::SocketInitFailed;
      return outcome;
    }

    if (config.use_udp_for_gameplay && udp_socket != kInvalidSock && outcome.server_udp_bind_number != 0) {
      if (!SetNonBlocking(udp_socket)) {
        Disconnect();
        outcome.status = HandshakeStatus::SocketInitFailed;
        return outcome;
      }
      server_udp_addr            = sockaddr_in{};
      server_udp_addr.sin_family = AF_INET;
      server_udp_addr.sin_port   = htons(outcome.server_udp_bind_number);
      inet_pton(AF_INET, config.server_host.c_str(), &server_udp_addr.sin_addr);
      use_udp = true;
    } else {
      CloseSock(udp_socket);
      use_udp = false;
    }

    connected = true;
    return outcome;
#else
    (void)config;
    outcome.status = HandshakeStatus::SocketInitFailed;
    return outcome;
#endif
  }

  auto DispatchCommand(const domain::PlayerCommand& command) -> bool {
#ifdef _WIN32
    if (!connected) {
      return false;
    }
    const std::vector<std::uint8_t> encoded = ClientWireCodec::EncodeClientInput(command);
    if (use_udp && udp_socket != kInvalidSock) {
      const int sent = sendto(
          udp_socket,
          reinterpret_cast<const char*>(encoded.data()),
          static_cast<int>(encoded.size()),
          0,
          reinterpret_cast<const sockaddr*>(&server_udp_addr),
          sizeof(server_udp_addr));
      return sent == static_cast<int>(encoded.size());
    }
    if (tcp_socket == kInvalidSock) {
      return false;
    }
    const std::vector<std::uint8_t> framed = ClientWireCodec::FrameTcpPacket(encoded);
    return SendAllTcp(tcp_socket, framed);
#else
    (void)command;
    return false;
#endif
  }

  auto PollSnapshots(std::vector<domain::WorldSnapshot>& out_snapshots) -> std::size_t {
#ifdef _WIN32
    if (!connected) {
      return 0;
    }
    std::size_t  count = 0;
    std::uint8_t buf[kMaxWirePacketBytes];

    if (udp_socket != kInvalidSock) {
      for (int iter = 0; iter < 64; ++iter) {
        const int n = recvfrom(udp_socket, reinterpret_cast<char*>(buf), sizeof(buf), 0, nullptr, nullptr);
        if (n <= 0) {
          break;
        }
        const std::optional<domain::WorldSnapshot> snap =
            ClientWireCodec::DecodeWorldSnapshot(std::span<const std::uint8_t>(buf, static_cast<std::size_t>(n)));
        if (snap.has_value()) {
          out_snapshots.push_back(snap.value());
          ++count;
        }
      }
    }

    if (tcp_socket != kInvalidSock) {
      for (int iter = 0; iter < 16; ++iter) {
        const int n = recv(tcp_socket, reinterpret_cast<char*>(buf), sizeof(buf), 0);
        if (n > 0) {
          tcp_recv_buf.insert(tcp_recv_buf.end(), buf, buf + n);
          continue;
        }
        if (n == 0) {
          Disconnect();
          break;
        }
        const int err = WSAGetLastError();
        if (err != WSAEWOULDBLOCK) {
          Disconnect();
        }
        break;
      }

      std::vector<std::uint8_t> payload;
      while (ClientWireCodec::TryExtractTcpFrame(tcp_recv_buf, payload)) {
        const std::optional<domain::WorldSnapshot> snap = ClientWireCodec::DecodeWorldSnapshot(payload);
        if (snap.has_value()) {
          out_snapshots.push_back(snap.value());
          ++count;
        }
      }
    }

    return count;
#else
    (void)out_snapshots;
    return 0;
#endif
  }
};

HyperionSocketClient::HyperionSocketClient()
    : impl_(std::make_unique<HyperionSocketClientImpl>()) {}

HyperionSocketClient::~HyperionSocketClient() = default;

auto HyperionSocketClient::ConnectAndHandshake(const NetworkClientConfig& config) -> HandshakeOutcome {
  return impl_->ConnectAndHandshake(config);
}

auto HyperionSocketClient::DispatchCommand(const domain::PlayerCommand& command) -> bool {
  return impl_->DispatchCommand(command);
}

auto HyperionSocketClient::PollSnapshots(std::vector<domain::WorldSnapshot>& out_snapshots) -> std::size_t {
  return impl_->PollSnapshots(out_snapshots);
}

auto HyperionSocketClient::IsConnected() const -> bool {
#ifdef _WIN32
  return impl_->connected;
#else
  return false;
#endif
}

auto HyperionSocketClient::Disconnect() -> void {
  impl_->Disconnect();
}

} // namespace hyperion::network
