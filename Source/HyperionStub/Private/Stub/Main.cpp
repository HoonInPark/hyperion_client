#include <iostream>

#include "Stub/StubScenarioRunner.h"

auto main() -> int {
  hyperion::stub::StubScenarioRunner runner(std::cout);
  runner.RunDefaultScenario();
  return 0;
}
