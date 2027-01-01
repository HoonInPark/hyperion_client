#include "HyperionUnrealModule.h"

#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogHyperionUnreal);

void FHyperionUnrealModule::StartupModule() {}

void FHyperionUnrealModule::ShutdownModule() {}

IMPLEMENT_PRIMARY_GAME_MODULE(FHyperionUnrealModule,
                              HyperionUnreal,
                              "HyperionClient");
