// Developed by Neko Creative Technologies
#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "TrapsHazards/Dnd5eTrapHazardRecord.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Dnd5eTrapHazardLibrary.generated.h"

UCLASS()
class DND5E_API UDnd5eTrapHazardLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Traps and Hazards")
 static bool CollectTrapHazardReferences(const FDnd5eTrapHazardRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics);
};
