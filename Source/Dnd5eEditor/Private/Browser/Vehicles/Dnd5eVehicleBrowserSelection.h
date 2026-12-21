#pragma once
#include "CoreMinimal.h"
#include "Vehicles/Dnd5eVehicleRecord.h"
#include "UObject/Object.h"
#include "Dnd5eVehicleBrowserSelection.generated.h"

UCLASS(Transient)
class UDnd5eVehicleBrowserSelection : public UObject
{
 GENERATED_BODY()
public:
 UPROPERTY(VisibleAnywhere, Transient, Category="Vehicles") FDnd5eVehicleRecord Record;
};
