// Developed by Neko Creative Technologies
#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Objects/Dnd5eObjectRecord.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Dnd5eObjectLibrary.generated.h"

UCLASS()
class DND5E_API UDnd5eObjectLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Object")
 static bool CollectObjectReferences(const FDnd5eObjectRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics);
};
