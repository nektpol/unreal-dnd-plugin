// Developed by Neko Creative Technologies
#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Vehicles/Dnd5eVehicleRecord.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Dnd5eVehicleLibrary.generated.h"

UCLASS()
class DND5E_API UDnd5eVehicleLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Vehicles")
 static bool CollectVehicleReferences(const FDnd5eVehicleRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics);
};
