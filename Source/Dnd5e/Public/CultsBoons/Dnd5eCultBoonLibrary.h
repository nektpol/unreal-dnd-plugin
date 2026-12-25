// Developed by Neko Creative Technologies
#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CultsBoons/Dnd5eCultBoonRecord.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Dnd5eCultBoonLibrary.generated.h"

UCLASS()
class DND5E_API UDnd5eCultBoonLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Cults and Boons")
 static bool CollectCultBoonReferences(const FDnd5eCultBoonRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics);
};
