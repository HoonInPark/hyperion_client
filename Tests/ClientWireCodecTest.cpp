#include <cstdint>
#include <vector>

#include "Network/ClientWireCodec.h"
#include "Session/ClientDomainSession.h"
#include "TestHarness.h"

using namespace hyperion::domain;
using namespace hyperion::network;

HYPERION_TEST(ProtocolMetadataAndTcpFramingRoundTrip) {
  EXPECT_EQ(ClientWireCodec::ExpectedProtocolVersion(), "1.0.0");
  EXPECT_EQ(ClientWireCodec::ExpectedSchemaSha256().size(), 64ULL);

  const std::vector<std::uint8_t> req = ClientWireCodec::EncodeHandshakeRequest(
      ClientWireCodec::ExpectedProtocolVersion(),
      ClientWireCodec::ExpectedSchemaSha256(),
      "codec_test",
      12345);
  EXPECT_TRUE(!req.empty());

  const std::vector<std::uint8_t> framed = ClientWireCodec::FrameTcpPacket(req);
  EXPECT_EQ(framed.size(), req.size() + 4);

  std::vector<std::uint8_t> recv_buf;
  std::vector<std::uint8_t> extracted;
  recv_buf.insert(recv_buf.end(), framed.begin(), framed.begin() + 3);
  EXPECT_FALSE(ClientWireCodec::TryExtractTcpFrame(recv_buf, extracted));

  recv_buf.insert(recv_buf.end(), framed.begin() + 3, framed.end());
  EXPECT_TRUE(ClientWireCodec::TryExtractTcpFrame(recv_buf, extracted));
  EXPECT_EQ(extracted.size(), req.size());
  EXPECT_TRUE(recv_buf.empty());
}

HYPERION_TEST(ClientInputEncodingAndCorruptBufferRejection) {
  PlayerCommand cmd{};
  cmd.sequence                             = 42;
  cmd.ack_server_tick                      = 10;
  cmd.client_timestamp_ms                  = 555;
  cmd.sender_entity_id                     = 7;
  cmd.expected_control_mode                = ControlMode::ZeroGThruster;
  cmd.look_angles                          = LookAngles{30.0f, -10.0f, 5.0f};
  cmd.orientation                          = Quat{0.0f, 0.0f, 0.0f, 1.0f};
  cmd.aim_origin_cm                        = Vec3{100.0f, 20.0f, 120.0f};
  cmd.aim_direction                        = Vec3{1.0f, 0.0f, 0.0f};
  cmd.movement.thrust_vector               = Vec3{0.0f, 1.0f, 0.0f};
  cmd.thruster_maneuver                    = ThrusterManeuver::Boost;
  cmd.thruster_duration_ms                 = 250;
  cmd.weapon_id                            = 2;
  cmd.fire_requested                       = true;
  cmd.throw_anti_gravity_grenade_requested = true;

  const std::vector<std::uint8_t> encoded = ClientWireCodec::EncodeClientInput(cmd);
  EXPECT_TRUE(!encoded.empty());

  const std::vector<std::uint8_t> ping = ClientWireCodec::EncodeHeartbeatPing(999);
  EXPECT_TRUE(!ping.empty());

  std::vector<std::uint8_t> garbage = {0xDE, 0xAD, 0xBE, 0xEF, 0x01, 0x02};
  EXPECT_FALSE(ClientWireCodec::DecodeHandshakeResponse(garbage).has_value());
  EXPECT_FALSE(ClientWireCodec::DecodeWorldSnapshot(garbage).has_value());
  EXPECT_FALSE(ClientWireCodec::DecodeHeartbeatPong(garbage).has_value());

  std::vector<std::uint8_t> bad_frame = {0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00};
  std::vector<std::uint8_t> out;
  EXPECT_FALSE(ClientWireCodec::TryExtractTcpFrame(bad_frame, out));
  EXPECT_TRUE(bad_frame.empty());
}

auto main() -> int {
  return hyperion::test::RunAllTests();
}
