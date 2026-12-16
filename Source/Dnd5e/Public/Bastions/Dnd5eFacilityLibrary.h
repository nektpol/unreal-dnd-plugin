// Developed by Neko Creative Technologies
#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Bastions/Dnd5eFacility.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Dnd5eFacilityLibrary.generated.h"

UCLASS()
class DND5E_API UDnd5eFacilityLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Facility")
 static bool CollectFacilityReferences(const FDnd5eFacility& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics);
};
