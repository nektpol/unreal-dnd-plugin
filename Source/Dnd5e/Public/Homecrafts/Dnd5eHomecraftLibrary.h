// Developed by Neko Creative Technologies
#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Homecrafts/Dnd5eHomecraftRecord.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Dnd5eHomecraftLibrary.generated.h"

UCLASS()
class DND5E_API UDnd5eHomecraftLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Homecrafts")
 static bool CollectHomecraftReferences(const FDnd5eHomecraftRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics);
};
