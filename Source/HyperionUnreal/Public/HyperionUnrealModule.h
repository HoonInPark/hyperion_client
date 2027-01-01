#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

DECLARE_LOG_CATEGORY_EXTERN(LogHyperionUnreal,
                            Log,
                            All);

class FHyperionUnrealModule final : public IModuleInterface {
 public:
  virtual void StartupModule() override;
  virtual void ShutdownModule() override;
};
