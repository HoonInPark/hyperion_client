#include <cstring>
#include <iostream>
#include <string_view>

#include "Stub/StubScenarioRunner.h"

auto main(int    argc,
          char** argv) -> int {
  std::string_view scenario = "default";
  for (int i = 1; i + 1 < argc; i += 2) {
    if (std::strcmp(argv[i], "--scenario") == 0) {
      scenario = argv[i + 1];
    }
  }

  hyperion::stub::StubScenarioRunner runner(std::cout);
  if (scenario == "asymmetric") {
    runner.RunAsymmetricMultiplayerScenario();
    return 0;
  }

  runner.RunDefaultScenario();
  return 0;
}
