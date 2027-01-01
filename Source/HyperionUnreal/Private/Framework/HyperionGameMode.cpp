#include "Framework/HyperionGameMode.h"

#include "Actors/HyperionCombatantActor.h"
#include "Framework/HyperionHUD.h"
#include "Framework/HyperionPlayerController.h"

AHyperionGameMode::AHyperionGameMode() {
  DefaultPawnClass      = AHyperionCombatantActor::StaticClass();
  PlayerControllerClass = AHyperionPlayerController::StaticClass();
  HUDClass              = AHyperionHUD::StaticClass();
}
