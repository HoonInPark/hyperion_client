#include <sstream>
#include <string>

#include "Stub/StubScenarioRunner.h"
#include "TestHarness.h"

HYPERION_TEST(DefaultScenarioRunsAndNarratesAllStages) {
  std::ostringstream                        oss;
  hyperion::stub::StubScenarioRunner        runner(oss);
  const hyperion::stub::StubScenarioSummary summary = runner.RunDefaultScenario();

  EXPECT_EQ(summary.ticks_ingested, 9ULL);
  EXPECT_EQ(summary.commands_sent, 8ULL);
  EXPECT_EQ(summary.duplicate_actions_blocked, 2ULL);
  EXPECT_EQ(summary.stale_snapshots_ignored, 1ULL);
  EXPECT_TRUE(summary.domain_events_logged >= 10ULL);
  EXPECT_EQ(summary.render_views_built, 3ULL);

  const std::string log = oss.str();
  EXPECT_TRUE(log.find("우주선(Starship)") != std::string::npos);
  EXPECT_TRUE(log.find("엄폐 해제 감지") != std::string::npos);
  EXPECT_TRUE(log.find("ZeroGThruster(6DoF 추진체)") != std::string::npos);
  EXPECT_TRUE(log.find("ZeroGDriftOnly(연료 고갈·관성 표류)") != std::string::npos);
  EXPECT_TRUE(log.find("추진체 카트리지 재장전") != std::string::npos);
  EXPECT_TRUE(log.find("RequestPending(중복 요청 차단)") != std::string::npos);
  EXPECT_TRUE(log.find("지구 중심부 엘리베이터(EarthCoreElevator)") != std::string::npos);
  EXPECT_TRUE(log.find("식민지 행성(ColonyPlanet)") != std::string::npos);
  EXPECT_TRUE(log.find("반중력 볼륨 소멸") != std::string::npos);
  EXPECT_TRUE(log.find("상태 변화 없음") != std::string::npos);
}

HYPERION_TEST(AsymmetricMultiplayerScenarioNarratesCaptureAndThermal) {
  std::ostringstream                        oss;
  hyperion::stub::StubScenarioRunner        runner(oss);
  const hyperion::stub::StubScenarioSummary summary = runner.RunAsymmetricMultiplayerScenario();

  EXPECT_EQ(summary.ticks_ingested, 5ULL);
  EXPECT_EQ(summary.commands_sent, 2ULL);
  EXPECT_EQ(summary.render_views_built, 2ULL);
  EXPECT_TRUE(summary.domain_events_logged >= 6ULL);

  const std::string log = oss.str();
  EXPECT_TRUE(log.find("열화상 이상 열원 탐지") != std::string::npos);
  EXPECT_TRUE(log.find("DBNO 빈사 제압") != std::string::npos);
  EXPECT_TRUE(log.find("생체인증 해제 완료") != std::string::npos);
  EXPECT_TRUE(log.find("아군 사살(Denial Kill)") != std::string::npos);
  EXPECT_TRUE(log.find("생체인증 무기 영구 벽돌화") != std::string::npos);
}

auto main() -> int {
  return hyperion::test::RunAllTests();
}
