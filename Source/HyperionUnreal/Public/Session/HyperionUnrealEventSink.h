#pragma once

#include "CoreMinimal.h"
#include "Interface/IDomainEventSink.h"
#include "Types/HyperionUnrealTypes.h"

class HYPERIONUNREAL_API FHyperionUnrealEventSink final : public hyperion::domain::IDomainEventSink {
 public:
  virtual void OnDomainEvent(const hyperion::domain::DomainEvent& Event) override;

  void DrainNotices(TArray<FHyperionDomainEventNotice>& OutNotices);

 private:
  static FString EventKindToString(hyperion::domain::DomainEventKind Kind);

  TArray<FHyperionDomainEventNotice> PendingNotices;
};
