#pragma once
#include "CoreMinimal.h"
#include "TrapsHazards/Dnd5eTrapHazardRecord.h"
#include "UObject/Object.h"
#include "Dnd5eTrapHazardBrowserSelection.generated.h"

UCLASS(Transient)
class UDnd5eTrapHazardBrowserSelection : public UObject
{
 GENERATED_BODY()
public:
 UPROPERTY(VisibleAnywhere, Transient, Category="Traps and Hazards") FDnd5eTrapHazardRecord Record;
};
