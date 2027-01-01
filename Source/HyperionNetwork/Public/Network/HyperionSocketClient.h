#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include "Interface/ICommandDispatcher.h"
#include "Network/NetworkClientConfig.h"
#include "Network/NetworkExport.h"
#include "Replication/PlayerCommand.h"
#include "Replication/WorldSnapshot.h"

namespace hyperion::network {

struct HyperionSocketClientImpl;

class HYPERIONNETWORK_API HyperionSocketClient final : public domain::ICommandDispatcher {
 public:
  HyperionSocketClient();
  ~HyperionSocketClient() override;

  HyperionSocketClient(const HyperionSocketClient&)                    = delete;
  auto operator=(const HyperionSocketClient&) -> HyperionSocketClient& = delete;
  HyperionSocketClient(HyperionSocketClient&&)                         = delete;
  auto operator=(HyperionSocketClient&&) -> HyperionSocketClient&      = delete;

  auto ConnectAndHandshake(const NetworkClientConfig& config) -> HandshakeOutcome;
  auto DispatchCommand(const domain::PlayerCommand& command) -> bool override;
  auto PollSnapshots(std::vector<domain::WorldSnapshot>& out_snapshots) -> std::size_t;
  auto IsConnected() const -> bool;
  auto Disconnect() -> void;

 private:
  std::unique_ptr<HyperionSocketClientImpl> impl_;
};

} // namespace hyperion::network
