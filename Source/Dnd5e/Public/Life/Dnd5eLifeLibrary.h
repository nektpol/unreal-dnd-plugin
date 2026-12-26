// Developed by Neko Creative Technologies
#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Life/Dnd5eLifeRecord.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Dnd5eLifeLibrary.generated.h"

UCLASS()
class DND5E_API UDnd5eLifeLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Life")
 static bool FindLifeEntry(const FDnd5eLifeSection& Section,int32 Number,FDnd5eLifeEntry& Out);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Life")
 static bool CollectLifeReferences(const FDnd5eLifeRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics);
};
