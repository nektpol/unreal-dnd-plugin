#pragma once
#include "CoreMinimal.h"
#include "Bastions/Dnd5eFacility.h"
#include "UObject/Object.h"
#include "Dnd5eFacilityBrowserSelection.generated.h"

UCLASS(Transient)
class UDnd5eFacilityBrowserSelection : public UObject
{
 GENERATED_BODY()
public:
 UPROPERTY(VisibleAnywhere, Transient, Category="Facility") FDnd5eFacility Record;
};
